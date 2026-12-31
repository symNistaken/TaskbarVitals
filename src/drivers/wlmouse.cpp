// WLMouse (VID 36A7): Beast X 8K, Beast X Mini / Mini Pro, Beast X Pro, Beast MAX, Sword X 8K, Beast G and
// their receivers. The Sword X 8K ids (A878 receiver, A879 cable) and its FFFF:0000 collection come from an
// owner's --dump (issue #75). The Beast X V2 8K receiver (A856) comes from an owner's --dump (issue #121): it
// exposes the same 65-byte FFFF:0000 collection on interface 2 as the other 8K receivers, so it gets the same
// query (HaloBattery sends it to every 36A7 product id). Its cable id is not known yet.
// Beast G (issue #237): A860 is its 8K receiver and A861 its cable, per the official WL MOUSE HUB device
// list as recorded by github.com/late-autumn-gif/mousedock (docs/device-db/mouse-db.json, same Feature 0 /
// 0x83 battery query), github.com/OpenMouse-Project/mouse-protocol (src/drivers/vendors.ts) and
// github.com/Zelozzzz/dorsal (src/dorsal/models.py). A860 was polled before as an unnamed cable.
// Read-only status query on the vendor collection (usage page FFFF, 65-byte feature report 0):
//   SET_FEATURE [00][00][00][02][02][00][83][00 ...], then GET_FEATURE report 0 until
//   [00][status][00][02][02][00][83][charging][battery%]; status A1 / A2 = answered, A0 = mouse asleep.
//   No checksum. The receiver answers for the mouse; a silent receiver means the mouse is asleep or off.
// From github.com/djnawara/mouse-gauge (verified on a Beast X 8K through its A883 receiver) and
// github.com/Waturus/HaloBattery (providers/wlmouse.py; A880 receiver confirmed on hardware).
// The original Beast X / Beast X 4K (A887 receiver, A888 cable) never answers that query. It has a 64-byte
// channel on FF1C:0092 instead:
//   request [04][crc lo][crc hi][1A][00 ...], reply [04][crc lo][crc hi][1A][00 00 00 00][battery%][charging].
//   The checksum is CRC-16/MODBUS over bytes 3..31. The cable answers only a request without one, and leaves
//   it 00 00 in its reply; the receiver takes both.
// From github.com/ferloom/Wireless-Device-Battery-Monitor (pull 1252, GPL-3.0, verified on an A887 and an
// A888). The checksum also matches the vendor app frames recorded by github.com/rrroyal/wlmouse-beastx, and
// github.com/mee7ya/wlmouse-cli reads the same byte. Not tested by us on hardware.
#include "drivers.h"

#include <algorithm>

namespace {

const USHORT kVid = 0x36A7;

// Cables come before receivers: a mouse on its cable with the receiver also plugged in shows up under both
// ids, so a cable that answers claims its receiver (`receiverPid`) and the mouse is listed once.
struct Model { USHORT pid; bool receiver; const wchar_t* name; USHORT receiverPid; };
const Model kModels[] = {
    { 0xA879, false, L"WLMouse Sword X 8K", 0xA878 },
    { 0xA884, false, L"WLMouse Beast X 8K", 0xA883 },
    { 0xA861, false, L"WLMouse Beast G", 0xA860 },
    { 0xA866, false, L"WLMouse mouse", 0 },
    { 0xA867, false, L"WLMouse mouse", 0 },
    { 0xA871, false, L"WLMouse Beast X Pro", 0xA870 },  // cable; tested on the charging Beast X Pro
    { 0xA856, true, L"WLMouse Beast X V2", 0 },  // 8K receiver; seen with a Beast X V2 Max
    { 0xA860, true, L"WLMouse Beast G", 0 },  // 8K receiver
    { 0xA868, true, L"WLMouse Beast X Mini Pro", 0 },
    { 0xA870, true, L"WLMouse Beast X Pro", 0 },
    { 0xA878, true, L"WLMouse Sword X 8K", 0 },
    { 0xA880, true, L"WLMouse Beast MAX", 0 },
    { 0xA883, true, L"WLMouse Beast X 8K", 0 },
    { 0xA885, true, L"WLMouse Beast X Mini", 0 },
};

enum class Reply { Battery, Asleep, None };

Reply Query(HidDev& d, int& pct, bool& charging) {
    std::vector<BYTE> req(65, 0);  // [0] = report id 0
    req[3] = 0x02;
    req[4] = 0x02;
    req[6] = 0x83;
    for (int attempt = 0; attempt < 2; ++attempt) {
        if (!d.SetFeature(req)) return Reply::None;
        for (int read = 0; read < 6; ++read) {
            Sleep(60);
            std::vector<BYTE> r;
            if (!d.GetFeature(0x00, r) || r.size() < 9) return Reply::None;
            if (r[3] != 0x02 || r[4] != 0x02 || r[6] != 0x83) continue;  // not the reply (yet)
            if (r[1] == 0xA0) return Reply::Asleep;
            if (r[1] != 0xA1 && r[1] != 0xA2) continue;  // still our own request echoed back
            if (r[8] > 100) return Reply::None;
            pct = r[8];
            charging = r[7] == 0x01;
            return Reply::Battery;
        }
    }
    return Reply::None;
}

constexpr USHORT kBeastXReceiver = 0xA887, kBeastXCable = 0xA888;

USHORT Crc16Modbus(const BYTE* p, size_t n) {
    USHORT crc = 0xFFFF;
    while (n--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++) crc = (USHORT)((crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1);
    }
    return crc;
}

bool QueryBeastX(HidDev& d, bool withCrc, int& pct, bool& charging) {
    std::vector<BYTE> req(64, 0);
    req[0] = 0x04;
    req[3] = 0x1A;
    if (withCrc) {
        USHORT crc = Crc16Modbus(&req[3], 29);
        req[1] = (BYTE)crc;
        req[2] = (BYTE)(crc >> 8);
    }
    d.Flush();
    if (!d.Write(req)) return false;
    const ULONGLONG end = GetTickCount64() + 350;
    std::vector<BYTE> r;
    for (;;) {
        int left = (int)((LONGLONG)end - (LONGLONG)GetTickCount64());
        if (left <= 0 || d.Read(r, left) < 0) return false;
        if (r.size() < 32 || r[0] != 0x04 || r[3] != 0x1A) continue;
        USHORT crc = (USHORT)(r[1] | (r[2] << 8));
        if (crc != 0 && crc != Crc16Modbus(&r[3], 29)) continue;
        if (r[8] < 1 || r[8] > 100) continue;  // 0: our own request echoed back
        pct = r[8];
        charging = r[9] != 0;
        return true;
    }
}

void PollBeastX(PollContext& ctx) {
    const std::wstring key = L"wlmouse:" + Hex4(kBeastXReceiver);  // one entry for the mouse on either connection
    for (USHORT pid : { kBeastXCable, kBeastXReceiver }) {  // the cable wins when both are connected
        if (ctx.IsClaimed(kVid, pid)) continue;
        for (const HidColl* c : ctx.Find(kVid, pid, [](const HidColl& c) {
                 return c.page() == 0xFF1C && c.usage() == 0x0092 && c.inLen() == 64 && c.outLen() == 64;
             })) {
            HidDev d;
            if (!d.Open(*c)) continue;
            DeviceStatus s;
            if (!QueryBeastX(d, false, s.percent, s.charging) && !QueryBeastX(d, true, s.percent, s.charging)) continue;
            s.key = key;
            s.name = L"WLMouse Beast X";
            s.kind = DeviceKind::Mouse;
            s.via = pid == kBeastXCable ? L"USB cable" : L"2.4 GHz receiver";
            s.graceSec = 1800;  // a sleeping mouse leaves the receiver silent
            ctx.Add(s, kVid, pid);
            ctx.Claim(kVid, kBeastXReceiver);
            break;
        }
    }
    // Silent but read before: only asleep, so keep it out of the "No battery info" list. A receiver that never
    // answered stays unclaimed, so its owner can still request support.
    if (ctx.SeenBefore(key)) ctx.Claim(kVid, kBeastXReceiver);
}

}  // namespace

void PollWlmouse(PollContext& ctx) {
    PollBeastX(ctx);
    for (const Model& m : kModels) {
        if (ctx.IsClaimed(kVid, m.pid)) continue;
        auto colls = ctx.Find(kVid, m.pid, [](const HidColl& c) { return c.page() == 0xFFFF && c.featLen() >= 65; });
        // Usage 0 is the collection that answers in both sources; try it first.
        std::stable_sort(colls.begin(), colls.end(), [](const HidColl* a, const HidColl* b) {
            return (a->usage() == 0) > (b->usage() == 0);
        });
        for (const HidColl* c : colls) {
            HidDev d;
            if (!d.OpenFeatureOnly(*c)) continue;
            int pct = -1;
            bool charging = false;
            Reply rep = Query(d, pct, charging);
            if (rep == Reply::None) continue;
            DeviceStatus s;
            s.key = L"wlmouse:" + Hex4(m.pid);
            s.name = m.name;
            s.kind = DeviceKind::Mouse;
            s.via = m.receiver ? L"2.4 GHz receiver" : L"USB cable";
            if (m.receiver) s.graceSec = 1800;  // a sleeping mouse can leave the receiver silent
            if (rep == Reply::Asleep) {
                s.asleep = true;  // shown with the last known value
            } else {
                s.percent = pct;
                s.charging = charging;
            }
            ctx.Add(s, kVid, m.pid);
            if (m.receiverPid) ctx.Claim(kVid, m.receiverPid);  // same mouse, already listed via its cable
            break;
        }
    }
}
