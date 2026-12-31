// Beast X (36A7:A887 receiver, A888 cable): report 04 battery query on FF1C:0092.
#include "../src/drivers/drivers.h"
#include <cassert>
#include <cstdio>

namespace {
std::vector<std::vector<BYTE>> pending, writes;
std::vector<BYTE> rawReply, crcReply;  // what the fake mouse answers to each request; empty = silent
int opens = 0, featureOpens = 0;

std::vector<BYTE> Frame(std::vector<BYTE> head) { head.resize(64, 0); return head; }
// Frames captured on real hardware (github.com/ferloom/Wireless-Device-Battery-Monitor, pull 1252).
const std::vector<BYTE> kCrcRequest = Frame({ 0x04, 0x6B, 0xAF, 0x1A });
const std::vector<BYTE> kReply96 = Frame({ 0x04, 0xC0, 0x13, 0x1A, 0, 0, 0, 0, 0x60, 0x00 });
const std::vector<BYTE> kRawRequest = Frame({ 0x04, 0x00, 0x00, 0x1A });
std::vector<BYTE> CableReply(BYTE level, BYTE charging) { return Frame({ 0x04, 0, 0, 0x1A, 0, 0, 0, 0, level, charging }); }

HidColl Collection(USHORT pid = 0xA887, USHORT page = 0xFF1C, USHORT usage = 0x0092, USHORT in = 64, USHORT out = 64) {
    HidColl c;
    c.vid = 0x36A7; c.pid = pid; c.iface = 0;
    c.caps.UsagePage = page; c.caps.Usage = usage;
    c.caps.InputReportByteLength = in; c.caps.OutputReportByteLength = out;
    return c;
}
PollContext Poll(std::vector<HidColl> colls = { Collection() }) {
    opens = featureOpens = 0; writes.clear(); pending.clear();
    PollContext ctx; ctx.colls = std::move(colls); PollWlmouse(ctx); return ctx;
}
void Answer(std::vector<BYTE> raw, std::vector<BYTE> crc) { rawReply = std::move(raw); crcReply = std::move(crc); }
}  // namespace

bool HidDev::Open(const HidColl& c) { ++opens; c_ = c; return true; }
bool HidDev::OpenFeatureOnly(const HidColl&) { ++featureOpens; return false; }
bool HidDev::SetFeature(const std::vector<BYTE>&) { assert(false); return false; }
bool HidDev::GetFeature(BYTE, std::vector<BYTE>&) { assert(false); return false; }
void HidDev::Close() {}
void HidDev::Flush() { pending.clear(); }
bool HidDev::Write(const std::vector<BYTE>& data, int) {
    assert(data == kRawRequest || data == kCrcRequest);  // nothing but the battery query is ever sent
    writes.push_back(data);
    const auto& reply = data == kRawRequest ? rawReply : crcReply;
    if (!reply.empty()) pending.push_back(reply);
    return true;
}
int HidDev::Read(std::vector<BYTE>& r, int timeout) {
    if (pending.empty()) { Sleep(timeout); return -1; }
    r = pending.front(); pending.erase(pending.begin()); return (int)r.size();
}
std::wstring Hex4(USHORT v) { wchar_t b[8]; swprintf(b, 8, L"%04X", v); return b; }

int main() {
    // The receiver, answering the plain request.
    Answer(kReply96, {});
    auto ctx = Poll();
    assert(ctx.out.size() == 1 && ctx.out[0].percent == 96 && !ctx.out[0].charging);
    assert(ctx.out[0].key == L"wlmouse:A887" && ctx.out[0].kind == DeviceKind::Mouse);
    assert(ctx.IsClaimed(0x36A7, 0xA887) && writes.size() == 1 && featureOpens == 0);

    // Answering only the request with a checksum.
    Answer({}, kReply96);
    ctx = Poll();
    assert(ctx.out.size() == 1 && ctx.out[0].percent == 96);
    assert(writes.size() == 2 && writes[1] == kCrcRequest);

    // The request echoed back (level 0) is not a reading; the reply behind the second request is.
    Answer(kRawRequest, kReply96);
    ctx = Poll();
    assert(ctx.out.size() == 1 && ctx.out[0].percent == 96);

    // The cable leaves the checksum empty and wins over the receiver: one mouse, one entry, same key.
    Answer(CableReply(42, 1), {});
    ctx = Poll({ Collection(0xA887), Collection(0xA888) });
    assert(ctx.out.size() == 1 && ctx.out[0].percent == 42 && ctx.out[0].charging);
    assert(ctx.out[0].via == L"USB cable" && ctx.out[0].key == L"wlmouse:A887");
    assert(ctx.IsClaimed(0x36A7, 0xA887) && ctx.IsClaimed(0x36A7, 0xA888) && opens == 1);

    // Damaged checksum, another command, impossible levels, short frame.
    auto damaged = kReply96; damaged[1] ^= 1;
    auto other = CableReply(50, 0); other[3] = 0x05;
    for (const auto& bad : { damaged, other, CableReply(0, 0), CableReply(101, 0), std::vector<BYTE>{ 0x04, 0, 0, 0x1A } }) {
        Answer(bad, bad);
        ctx = Poll();
        assert(ctx.out.empty() && !ctx.IsClaimed(0x36A7, 0xA887));
    }

    // Asleep or off: nothing is reported (the app keeps the last level) and the poll stays short.
    Answer({}, {});
    auto start = GetTickCount64();
    ctx = Poll();
    assert(ctx.out.empty() && writes.size() == 2 && GetTickCount64() - start < 1200);

    // A mouse read before is only asleep: claimed, so it is not listed as unsupported meanwhile.
    std::set<std::wstring> seen{ L"wlmouse:A887" };
    PollContext known; known.colls = { Collection() }; known.seenBefore = &seen;
    PollWlmouse(known);
    assert(known.out.empty() && known.IsClaimed(0x36A7, 0xA887));

    // Any other collection or product is never opened.
    for (const auto& c : { Collection(0xA887, 0xFF1D), Collection(0xA887, 0xFF1C, 0x0001), Collection(0xA887, 0xFF1C, 0x0092, 9),
                           Collection(0xA887, 0xFF1C, 0x0092, 64, 9), Collection(0xA883), Collection(0xA889) }) {
        ctx = Poll({ c });
        assert(opens == 0 && featureOpens == 0 && writes.empty() && ctx.out.empty());
    }
    std::puts("WLMouse Beast X driver: receiver, cable, checksum, echo, invalid replies, timeout, matching OK");
}
