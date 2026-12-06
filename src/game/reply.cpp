// ===== AUTO DRIVER GHOST (tempel di replay.cpp, tepat di bawah AutoDriverCompute) =====
// Include yang dibutuhkan di atas replay.cpp:
//   <chrono> <cmath> <cstdio> <string> <vector> <algorithm> <sys/stat.h> <unistd.h>
// Dan deklarasi di header yang sama dengan AutoDriverCompute:
//   bool AutoDriverLine(float& steer, float& gas, float& brake, bool& nos);
// Di AutoDriverPad (auto_driver.cpp) ganti satu baris:
//   bool ok = AutoDriverLine(steer, gas, brake, nos);
//   if (ok == false) ok = AutoDriverCompute(steer, gas, brake, nos);

#define ADL_LOG(...) ((void)0)   // TODO: sambungkan ke logger repo kalau mau

namespace adl {

constexpr int   kGA = 12, kGB = 14;  // m[12]=x, m[14]=z (m[13]=tinggi, dibuang)
constexpr float kUnit = 1.f;         // kali kalau satuan game bukan meter
constexpr float kSteerDead = 0.24f;  // kompensasi deadzone stik; 0 = mati

struct V2 { float x, z; };
struct CarState { V2 p; float heading; float speed; bool hk; };  // hk = heading sudah diketahui
struct DriveOut { float steer, gas, brake; };

static inline float Clamp(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float Wrap(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static inline float Dist(V2 a, V2 b) { return hypotf(a.x - b.x, a.z - b.z); }

// Haluskan titik jadi garis (Catmull-Rom), ~8 m per titik
static std::vector<V2> Densify(const std::vector<V2>& s, float step = 8.f) {
  std::vector<V2> o; int n = (int)s.size();
  for (int i = 0; i + 1 < n; i++) {
    V2 p0 = s[i ? i - 1 : 0], p1 = s[i], p2 = s[i + 1], p3 = s[i + 2 < n ? i + 2 : n - 1];
    int k = std::max(1, (int)(Dist(p1, p2) / step));
    for (int j = 0; j < k; j++) {
      float t = (float)j / k, t2 = t * t, t3 = t2 * t;
      auto f = [&](float a, float b, float c, float d) {
        return 0.5f * ((2 * b) + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t2 + (-a + 3 * b - 3 * c + d) * t3); };
      o.push_back({f(p0.x, p1.x, p2.x, p3.x), f(p0.z, p1.z, p2.z, p3.z)});
    }
  }
  if (n) o.push_back(s.back());
  return o;
}

struct Rec {
  std::vector<V2> pts;
  void Feed(V2 p, float step = 6.f) { if (pts.empty() || Dist(pts.back(), p) >= step) pts.push_back(p); }
};

struct LineFollower {
  float vTop = 75, latG = 16, brakeDecel = 26, lookMin = 10, lookGain = 0.45f;
  float steerRate = 4.0f, maxAng = 0.5f, steerSign = 1.f;   // steerSign=-1 kalau setir kebalik
  bool  reverseViaBrake = true;
  size_t idx = 0; float steer = 0, prevSpeed = 0, stuckT = 0, revT = 0, cautionT = 0;
  float lastV = 0, lastErr = 0;

  void Reset() { idx = 0; steer = prevSpeed = stuckT = revT = cautionT = 0; }

  DriveOut Update(const CarState& c, const std::vector<V2>& path, float dt) {
    if (path.size() < 3) return {0, 0, 0};
    size_t best = idx; float bd = 1e9f;
    for (size_t i = idx > 5 ? idx - 5 : 0; i < std::min(path.size(), idx + 40); i++) {
      float d = Dist(c.p, path[i]); if (d < bd) { bd = d; best = i; }
    }
    idx = best;
    if (cautionT > 0) cautionT -= dt;

    float L = lookMin + lookGain * std::max(0.f, c.speed); if (cautionT > 0) L *= 0.7f;
    V2 cur = c.p, tgt = path.back(); float rem = L;
    for (size_t i = idx + 1; i < path.size(); i++) {
      float d = Dist(cur, path[i]);
      if (d >= rem) { float t = rem / std::max(d, 0.001f);
        tgt = {cur.x + (path[i].x - cur.x) * t, cur.z + (path[i].z - cur.z) * t}; break; }
      rem -= d; cur = path[i];
    }
    float err = Wrap(atan2f(tgt.x - c.p.x, tgt.z - c.p.z) - c.heading);
    float want = Clamp(err / maxAng, -1.f, 1.f);

    if (revT > 0) {
      revT -= dt; prevSpeed = c.speed;
      return {-want * steerSign, 0.f, reverseViaBrake ? 1.f : 0.f};
    }

    float vTgt = vTop, acc = 0;
    for (size_t i = idx + 1; i + 1 < path.size() && acc < 120; i++) {
      acc += Dist(path[i - 1], path[i]);
      V2 a = {path[i].x - path[i - 1].x, path[i].z - path[i - 1].z};
      V2 b = {path[i + 1].x - path[i].x, path[i + 1].z - path[i].z};
      float ang = fabsf(Wrap(atan2f(b.x, b.z) - atan2f(a.x, a.z)));
      float curv = ang / std::max(0.5f * (hypotf(a.x, a.z) + hypotf(b.x, b.z)), 1.f);
      float vc = sqrtf(latG / std::max(curv, 0.0005f));
      vTgt = std::min(vTgt, sqrtf(vc * vc + 2 * brakeDecel * acc));
    }
    if (cautionT > 0) vTgt *= 0.8f;
    lastV = vTgt; lastErr = err;

    steer += Clamp(want - steer, -steerRate * dt, steerRate * dt);
    DriveOut o; o.steer = steer * steerSign;
    float dv = vTgt - c.speed;
    o.brake = dv < -1.5f ? Clamp(-dv / 8, 0.f, 1.f) : 0.f;
    o.gas   = dv >= -1.5f ? Clamp(0.35f + dv / 6, 0.f, 1.f) : 0.f;

    if (prevSpeed > 12 && (prevSpeed - c.speed) / std::max(dt, 0.001f) > 45) { revT = 0.8f; cautionT = 2.5f; }
    if (c.speed < 1.5f && o.gas > 0.5f) { stuckT += dt; if (stuckT > 1.2f) { revT = 1.0f; stuckT = 0; cautionT = 2.5f; } }
    else stuckT = 0;
    prevSpeed = c.speed;
    return o;
  }
};

// ---- ghost: simpan/muat 1 file per trek (format teks "x,z" per baris) ----
static const std::string& GhostDir() {
  static std::string dir = [] {
    const char* c[] = {"/sdcard/Download/ghost/", "/storage/emulated/0/Download/ghost/", "/sdcard/ghost/"};
    for (auto d : c) {
      mkdir(d, 0777);
      std::string t = std::string(d) + ".t";
      if (FILE* f = fopen(t.c_str(), "w")) { fclose(f); remove(t.c_str()); return std::string(d); }
    }
    return std::string();
  }();
  return dir;
}
static std::string GhostPath(uint32_t id) { char b[32]; snprintf(b, sizeof b, "%u.txt", id); return GhostDir() + b; }
static bool LoadGhost(uint32_t id, std::vector<V2>& out) {
  out.clear(); if (GhostDir().empty()) return false;
  FILE* f = fopen(GhostPath(id).c_str(), "r"); if (!f) return false;
  float x, z; while (fscanf(f, " %f , %f", &x, &z) == 2) out.push_back({x, z});
  fclose(f); return out.size() > 20;
}
static void SaveGhost(uint32_t id, const std::vector<V2>& pts) {
  if (GhostDir().empty()) return;
  FILE* f = fopen(GhostPath(id).c_str(), "w"); if (!f) return;
  for (auto& p : pts) fprintf(f, "%.1f,%.1f\n", p.x, p.z);
  fclose(f);
}

static LineFollower g_lf;
static uint32_t g_trackId = 0, g_playerConn = 0;

// ---- baca mobil dari g_conns (sama seperti AutoDriverCompute) ----
static bool ConnPos(uint32_t conn, V2& p) {
  if (!Committed(conn, kConnBody + 0x40)) return false;
  Mat b = ReadMat(conn + kConnBody);
  float x = b.m[kGA], z = b.m[kGB];
  if (!std::isfinite(x) || !std::isfinite(z) || fabsf(x) > 1e6f || fabsf(z) > 1e6f) return false;
  p = {x * kUnit, z * kUnit}; return true;
}
static bool CamPos(V2& c) {
  Vec cam;
  if (!PlayerMiddle(cam)) return false;
  c = {cam.x, cam.z};
  return std::isfinite(c.x) && std::isfinite(c.z);
}

// mobil pemain = conn terdekat ke kamera; heading & speed dari delta posisi
static bool ReadPlayer(CarState& s, float dt) {
  V2 cam; if (!CamPos(cam)) return false;
  uint32_t best = 0; float bd = 1e30f; V2 bp{0, 0};
  for (auto& kv : g_conns) {
    uint32_t conn = kv.first;
    if (g_clock - kv.second.clock > kAlive) continue;
    V2 p; if (!ConnPos(conn, p)) continue;
    float d = Dist(p, cam); if (d < bd) { bd = d; best = conn; bp = p; }
  }
  if (!best) return false;
  g_playerConn = best;
  static V2 prev = {0, 0}; static bool has = false, headKnown = false; static float hd = 0;
  if (!has || Dist(bp, prev) > 150.f) { prev = bp; has = true; headKnown = false; }   // loncat = race baru
  float len = Dist(bp, prev);
  if (len > 0.05f) { hd = atan2f(bp.x - prev.x, bp.z - prev.z); headKnown = true; }
  s.p = bp; s.speed = len / dt; s.heading = hd; s.hk = headKnown;
  if (g_lf.revT > 0) s.heading = Wrap(hd + 3.14159265f);   // lagi mundur: arah gerak = belakang mobil
  prev = bp;
  return true;
}

// ---- rekam semua lawan; yang jaraknya paling jauh = pemimpin = ghost ----
struct Trk { uint32_t addr = 0; V2 last{0, 0}; bool has = false; float dist = 0; Rec rec; };
static Trk g_trk[8]; static int g_trkN = 0;
static int g_sl = -1; static size_t g_sn = 0;
static void TrkReset() { for (auto& t : g_trk) t = Trk(); g_trkN = 0; g_sl = -1; g_sn = 0; }

// simpan jalur pemimpin (jarak tempuh terjauh); force = simpan sisa rekaman sekarang juga
static void SaveLeader(bool force) {
  int l = -1; float bd = 0; for (int i = 0; i < g_trkN; i++) if (g_trk[i].dist > bd) { bd = g_trk[i].dist; l = i; }
  if (l < 0) return;
  auto& R = g_trk[l].rec.pts;
  if (R.size() > 20 && (force || l != g_sl || R.size() >= g_sn + 20)) { g_sl = l; g_sn = R.size(); SaveGhost(g_trackId, R); }
}

static void RecordRivals() {
  for (auto& kv : g_conns) {
    uint32_t conn = kv.first;
    if (g_clock - kv.second.clock > kAlive) continue;
    if (conn == g_playerConn) continue;
    V2 p; if (!ConnPos(conn, p)) continue;
    int k = -1; for (int i = 0; i < g_trkN; i++) if (g_trk[i].addr == conn) { k = i; break; }
    if (k < 0) { if (g_trkN >= 8) continue; k = g_trkN++; g_trk[k].addr = conn; }
    Trk& t = g_trk[k];
    if (t.has) t.dist += Dist(p, t.last);
    t.last = p; t.has = true; t.rec.Feed(p);
  }
  SaveLeader(false);
}

static uint32_t PosId(V2 p) {   // ID trek dari posisi start (grid beda tiap race)
  int a = (int)lroundf(p.x / 10), b = (int)lroundf(p.z / 10);
  return (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u;
}

}  // namespace adl

bool AutoDriverLine(float& steer, float& gas, float& brake, bool& nos) {
  using namespace adl;
  static V2 lastP = {0, 0}; static bool first = true;
  static std::vector<V2> path; static bool haveGhost = false;
  static auto lastT = std::chrono::steady_clock::now();

  auto t = std::chrono::steady_clock::now();
  float dt = Clamp(std::chrono::duration<float>(t - lastT).count(), 0.005f, 0.05f); lastT = t;
  CarState c; if (!ReadPlayer(c, dt)) return false;

  bool jumped = first || Dist(c.p, lastP) > 150.f;           // race baru / retry
  lastP = c.p; first = false;
  if (jumped) {
    if (!haveGhost) SaveLeader(true);                        // simpan sisa rekaman race sebelumnya
    g_trackId = PosId(c.p); g_lf.Reset(); TrkReset();
    std::vector<V2> gh; haveGhost = LoadGhost(g_trackId, gh);
    path = haveGhost ? Densify(gh) : std::vector<V2>();
  }

  if (!haveGhost) { RecordRivals(); return false; }          // belum ada ghost: AutoDriverCompute nyetir, kita rekam
  if (!c.hk) return false;                                   // belum gerak: heading belum diketahui
  if (g_lf.idx + 3 >= path.size()) return false;             // ghost habis: serahkan ke AutoDriverCompute

  DriveOut o = g_lf.Update(c, path, dt);
  float s = o.steer;
  if (fabsf(s) > 0.02f) s = (s < 0 ? -1.f : 1.f) * (kSteerDead + (1.f - kSteerDead) * fabsf(s));
  steer = s; gas = o.gas * 255.f; brake = o.brake * 255.f;
  nos = g_lf.lastV >= g_lf.vTop * 0.9f && fabsf(g_lf.lastErr) < 0.08f && c.speed > 25.f && o.brake < 0.01f;
  return true;
}
