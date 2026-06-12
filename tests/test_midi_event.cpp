/*
    Unit tests for CMidiEvent (MidiEvent.h) — the value type carried through
    the whole engine — and the patch helpers that live alongside it.
*/

#include <catch2/catch_test_macros.hpp>

#include "MidiEvent.h"

TEST_CASE("a default constructed event is empty", "[midievent]")
{
    CMidiEvent ev;

    CHECK(ev.type() == MIDI_NONE);
    CHECK(ev.deltaTime() == 0);
    CHECK(ev.channel() == 0);
    CHECK(ev.note() == 0);
    CHECK(ev.velocity() == 0);
    CHECK(ev.getDuration() == 0);
}

TEST_CASE("note on/off factories fill every field", "[midievent]")
{
    CMidiEvent ev;
    ev.noteOnEvent(12, 3, 60, 100);

    CHECK(ev.type() == MIDI_NOTE_ON);
    CHECK(ev.deltaTime() == 12);
    CHECK(ev.channel() == 3);
    CHECK(ev.note() == 60);
    CHECK(ev.velocity() == 100);

    ev.noteOffEvent(5, 2, 64, 0);
    CHECK(ev.type() == MIDI_NOTE_OFF);
    CHECK(ev.deltaTime() == 5);
    CHECK(ev.channel() == 2);
    CHECK(ev.note() == 64);
    CHECK(ev.velocity() == 0);
}

TEST_CASE("control and program change factories use the data aliases", "[midievent]")
{
    CMidiEvent cc;
    cc.controlChangeEvent(0, 1, MIDI_SUSTAIN, 127);
    CHECK(cc.type() == MIDI_CONTROL_CHANGE);
    CHECK(cc.data1() == MIDI_SUSTAIN);
    CHECK(cc.data2() == 127);

    CMidiEvent pc;
    pc.programChangeEvent(0, 4, 19); // church organ
    CHECK(pc.type() == MIDI_PROGRAM_CHANGE);
    CHECK(pc.programme() == 19);
    CHECK(pc.channel() == 4);
    CHECK(pc.velocity() == 0);
}

TEST_CASE("pitch bend and pressure factories set their type codes", "[midievent]")
{
    CMidiEvent bend;
    bend.pitchBendEvent(2, 0, 0x00, 0x40);
    CHECK(bend.type() == MIDI_PITCH_BEND);
    CHECK(bend.data1() == 0x00);
    CHECK(bend.data2() == 0x40);

    CMidiEvent poly;
    poly.notePressure(0, 5, 62, 88);
    CHECK(poly.type() == MIDI_NOTE_PRESSURE);
    CHECK(poly.note() == 62);
    CHECK(poly.velocity() == 88);

    CMidiEvent chan;
    chan.channelPressure(0, 6, 77);
    CHECK(chan.type() == MIDI_CHANNEL_PRESSURE);
    CHECK(chan.data1() == 77);
    CHECK(chan.velocity() == 0);
}

TEST_CASE("meta events store the pseudo-event type verbatim", "[midievent]")
{
    CMidiEvent ev;
    ev.metaEvent(7, MIDI_PB_timeSignature, 3, 4);

    CHECK(ev.type() == MIDI_PB_timeSignature);
    CHECK(ev.deltaTime() == 7);
    CHECK(ev.channel() == 0);
    CHECK(ev.data1() == 3);
    CHECK(ev.data2() == 4);
}

TEST_CASE("delta time arithmetic accumulates", "[midievent]")
{
    CMidiEvent ev;
    ev.setDeltaTime(10);
    CHECK(ev.deltaTime() == 10);

    ev.addDeltaTime(5);
    CHECK(ev.deltaTime() == 15);

    ev.subtractDeltaTime(3);
    CHECK(ev.deltaTime() == 12);
}

TEST_CASE("transpose shifts the note", "[midievent]")
{
    CMidiEvent ev;
    ev.noteOnEvent(0, 0, 60, 64);

    ev.transpose(12);
    CHECK(ev.note() == 72);

    ev.transpose(-24);
    CHECK(ev.note() == 48);
}

TEST_CASE("track number round-trips", "[midievent]")
{
    CMidiEvent ev;
    ev.setTrack(5);
    CHECK(ev.track() == 5);
}

TEST_CASE("duration round-trips", "[midievent]")
{
    CMidiEvent ev;
    ev.setDuration(480);
    CHECK(ev.getDuration() == 480);
}

TEST_CASE("getNextMergedEvent returns the earlier event and rebases the other", "[midievent][merge]")
{
    CMidiEvent first, second;
    first.noteOnEvent(10, 0, 60, 64);
    second.noteOnEvent(25, 1, 62, 64);

    CMidiEvent merged = first.getNextMergedEvent(second);

    // The earlier event comes back as a copy...
    CHECK(merged.type() == MIDI_NOTE_ON);
    CHECK(merged.note() == 60);
    CHECK(merged.deltaTime() == 10);

    // ...the consumed original is cleared...
    CHECK(first.type() == MIDI_NONE);

    // ...and the later event's delta is now relative to the returned one.
    CHECK(second.type() == MIDI_NOTE_ON);
    CHECK(second.deltaTime() == 15);
}

TEST_CASE("getNextMergedEvent picks the other event when it is earlier", "[midievent][merge]")
{
    CMidiEvent first, second;
    first.noteOnEvent(30, 0, 60, 64);
    second.noteOnEvent(8, 1, 62, 64);

    CMidiEvent merged = first.getNextMergedEvent(second);

    CHECK(merged.note() == 62);
    CHECK(merged.deltaTime() == 8);
    CHECK(second.type() == MIDI_NONE);
    CHECK(first.deltaTime() == 22);
}

TEST_CASE("getNextMergedEvent prefers this event on a delta-time tie", "[midievent][merge]")
{
    CMidiEvent first, second;
    first.noteOnEvent(10, 0, 60, 64);
    second.noteOnEvent(10, 1, 62, 64);

    CMidiEvent merged = first.getNextMergedEvent(second);

    CHECK(merged.note() == 60);
    CHECK(first.type() == MIDI_NONE);
    CHECK(second.deltaTime() == 0);
}

TEST_CASE("isPianoOrOrganPatch accepts pianos and organs only", "[midievent]")
{
    CHECK(isPianoOrOrganPatch(GM_PIANO_PATCH)); // 0, acoustic grand
    CHECK(isPianoOrOrganPatch(7));              // top of the piano family
    CHECK_FALSE(isPianoOrOrganPatch(8));        // celesta
    CHECK_FALSE(isPianoOrOrganPatch(15));       // dulcimer
    CHECK(isPianoOrOrganPatch(16));             // drawbar organ
    CHECK(isPianoOrOrganPatch(23));             // tango accordion
    CHECK_FALSE(isPianoOrOrganPatch(24));       // nylon guitar
    CHECK_FALSE(isPianoOrOrganPatch(-1));
    CHECK_FALSE(isPianoOrOrganPatch(128));
}
