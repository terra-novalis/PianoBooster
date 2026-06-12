/*
    Unit tests for CBar (Bar.h/Bar.cpp) — time signature tracking and bar/beat
    counting.

    Notes on the engine's conventions, relied on throughout:
    - CMidiFile::getPulsesPerQuarterNote() is statically initialised to 96
      (DEFAULT_PPQN), so beat lengths are sane without loading a MIDI file.
    - addDeltaTime() takes ticks scaled by SPEED_ADJUST_FACTOR, and a beat
      only rolls over once the accumulated delta *exceeds* one beat length.
    - setTimeSig(0, 0) clears the start signature and resets counters; the
      current signature then defaults to 4/4.
*/

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Bar.h"
#include "MidiFile.h"
#include "Util.h"

namespace {

// One beat's worth of addDeltaTime() ticks for the bar's current time sig
qint64 beatTicks(CBar& bar)
{
    return bar.getBeatLength() * SPEED_ADJUST_FACTOR;
}

} // namespace

TEST_CASE("pulses per quarter note defaults to 96", "[bar]")
{
    CHECK(CMidiFile::getPulsesPerQuarterNote() == 96);
}

TEST_CASE("a default constructed bar is in 4/4 at bar zero", "[bar]")
{
    CBar bar;

    int top = -1, bottom = -1;
    bar.getTimeSig(&top, &bottom);
    CHECK(top == 4);
    CHECK(bottom == 4);

    CHECK(bar.getBeatLength() == 96);  // ppqn * 4 / denominator
    CHECK(bar.getBarLength() == 384);  // beat length * numerator
    CHECK(bar.getBarNumber() == 0);
    CHECK_FALSE(bar.seekingBarNumber());
}

TEST_CASE("setTimeSig round-trips after clearing to zero", "[bar]")
{
    CBar bar;
    bar.setTimeSig(0, 0);
    bar.setTimeSig(3, 4);

    int top = 0, bottom = 0;
    bar.getTimeSig(&top, &bottom);
    CHECK(top == 3);
    CHECK(bottom == 4);
    CHECK(bar.getBeatLength() == 96);
    CHECK(bar.getBarLength() == 288);
}

TEST_CASE("compound time gets shorter beats", "[bar]")
{
    CBar bar;
    bar.setTimeSig(0, 0);
    bar.setTimeSig(6, 8);

    CHECK(bar.getBeatLength() == 48);  // 96 * 4 / 8
    CHECK(bar.getBarLength() == 288);  // 48 * 6
}

TEST_CASE("addDeltaTime advances the bar counter once a full bar elapses", "[bar]")
{
    CBar bar; // 4/4
    bar.readEventBits(); // discard anything from construction

    // Just over one bar of ticks: the beat rollover needs delta > beat length
    bar.addDeltaTime(4 * beatTicks(bar) + 1);

    CHECK(bar.getBarNumber() == 1);
    CHECK((bar.readEventBits() & EVENT_BITS_newBarNumber) != 0);
}

TEST_CASE("a partial bar moves the bar position but not the counter", "[bar]")
{
    CBar bar; // 4/4
    bar.addDeltaTime(2 * beatTicks(bar) + 1);

    CHECK(bar.getBarNumber() == 0);
    CHECK(bar.getCurrentBarPos() == Catch::Approx(0.5).margin(0.01));
}

TEST_CASE("several bars accumulate", "[bar]")
{
    CBar bar;
    bar.setTimeSig(0, 0);
    bar.setTimeSig(3, 4);

    bar.addDeltaTime(9 * beatTicks(bar) + 1); // three full 3/4 bars

    CHECK(bar.getBarNumber() == 3);
}

TEST_CASE("readEventBits clears on read", "[bar]")
{
    CBar bar;
    bar.readEventBits();
    bar.addDeltaTime(4 * beatTicks(bar) + 1);

    eventBits_t first = bar.readEventBits();
    CHECK((first & EVENT_BITS_newBarNumber) != 0);
    CHECK(bar.readEventBits() == 0);
}

TEST_CASE("reset returns to bar zero in default time", "[bar]")
{
    CBar bar;
    bar.addDeltaTime(8 * beatTicks(bar) + 1);
    REQUIRE(bar.getBarNumber() == 2);

    bar.reset();

    CHECK(bar.getBarNumber() == 0);
    int top = 0, bottom = 0;
    bar.getTimeSig(&top, &bottom);
    CHECK(top == 4);
    CHECK(bottom == 4);
}

TEST_CASE("rewind keeps the start time signature but restarts counting", "[bar]")
{
    CBar bar;
    bar.setTimeSig(0, 0);
    bar.setTimeSig(3, 4); // becomes the piece's start signature

    bar.addDeltaTime(3 * beatTicks(bar) + 1);
    REQUIRE(bar.getBarNumber() == 1);

    bar.rewind();

    CHECK(bar.getBarNumber() == 0);
    int top = 0, bottom = 0;
    bar.getTimeSig(&top, &bottom);
    CHECK(top == 3);
    CHECK(bottom == 4);
}

TEST_CASE("setPlayFromBar seeks until the target bar is reached", "[bar]")
{
    CBar bar; // 4/4
    bar.setPlayFromBar(1.0);
    CHECK(bar.seekingBarNumber());

    // Feed a full bar of ticks; the bar position reaches 1.0 and seeking stops
    bar.addDeltaTime(4 * beatTicks(bar) + 1);
    CHECK_FALSE(bar.seekingBarNumber());
    CHECK(bar.getBarNumber() == 1);
}
