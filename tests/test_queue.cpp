/*
    Unit tests for CQueue<TYPE> (Queue.h) — the circular FIFO passing MIDI
    events between the engine and the GUI.

    Overflow/underflow guard paths assert() and are therefore not exercised
    here; the tests stay within capacity.
*/

#include <catch2/catch_test_macros.hpp>

#include "Queue.h"

TEST_CASE("a new queue is empty with full space", "[queue]")
{
    CQueue<int> q(4);

    CHECK(q.length() == 0);
    CHECK(q.space() == 4);
}

TEST_CASE("items pop in FIFO order", "[queue]")
{
    CQueue<int> q(4);
    q.push(10);
    q.push(20);
    q.push(30);

    CHECK(q.pop() == 10);
    CHECK(q.pop() == 20);
    CHECK(q.pop() == 30);
    CHECK(q.length() == 0);
}

TEST_CASE("length and space track pushes and pops", "[queue]")
{
    CQueue<int> q(3);

    q.push(1);
    CHECK(q.length() == 1);
    CHECK(q.space() == 2);

    q.push(2);
    CHECK(q.length() == 2);
    CHECK(q.space() == 1);

    q.pop();
    CHECK(q.length() == 1);
    CHECK(q.space() == 2);
}

TEST_CASE("queue can be filled to capacity", "[queue]")
{
    CQueue<int> q(3);
    q.push(1);
    q.push(2);
    q.push(3);

    CHECK(q.length() == 3);
    CHECK(q.space() == 0);
}

TEST_CASE("FIFO order survives wraparound of the circular buffer", "[queue]")
{
    CQueue<int> q(3);

    // Advance head/tail so subsequent pushes wrap past the end of the buffer
    q.push(1);
    q.push(2);
    CHECK(q.pop() == 1);
    CHECK(q.pop() == 2);

    q.push(3);
    q.push(4);
    q.push(5); // physically wraps to slot 0

    CHECK(q.length() == 3);
    CHECK(q.pop() == 3);
    CHECK(q.pop() == 4);
    CHECK(q.pop() == 5);
}

TEST_CASE("clear empties the queue and it remains usable", "[queue]")
{
    CQueue<int> q(3);
    q.push(7);
    q.push(8);

    q.clear();
    CHECK(q.length() == 0);
    CHECK(q.space() == 3);

    q.push(9);
    CHECK(q.pop() == 9);
}

TEST_CASE("index peeks relative to the tail without removing", "[queue]")
{
    CQueue<int> q(4);
    q.push(10);
    q.push(20);
    q.push(30);

    CHECK(q.index(0) == 10);
    CHECK(q.index(1) == 20);
    CHECK(q.index(2) == 30);
    CHECK(q.length() == 3); // peeking removed nothing

    q.pop();
    CHECK(q.index(0) == 20); // index 0 follows the tail
}

TEST_CASE("push returns a pointer to the stored copy", "[queue]")
{
    CQueue<int> q(2);

    int* stored = q.push(42);
    REQUIRE(stored != nullptr);
    CHECK(*stored == 42);

    // The engine mutates stored events in place via this pointer
    *stored = 99;
    CHECK(q.pop() == 99);
}
