/*********************************************************************************/
/*!
@file           Queue.h

@brief          xxxx.

@author         L. J. Barman

    Copyright (c)   2008-2013, L. J. Barman, all rights reserved

    This file is part of the PianoBooster application

    PianoBooster is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    PianoBooster is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with PianoBooster.  If not, see <http://www.gnu.org/licenses/>.

*/
/*********************************************************************************/

#pragma once

#include <atomic>
#include <cassert>
#include <vector>

// Lock-light circular FIFO; one thread may push() while another pops()
template <class TYPE>
class CQueue
{
public:
    explicit CQueue(int size) : m_buffer(size), m_size(size)
    {
        clear();
    }

    void clear()
    {
        m_count = 0;
        m_head = m_tail = 0;
    }

    // Pushes the item into the queue; returns a pointer to the stored copy.
    TYPE* push(TYPE c)
    {
        if (!space())
        {
            assert(false);
            return nullptr;
        }
        TYPE* itemPtr = &m_buffer[m_head];
        m_buffer[m_head] = c;
        m_head++;
        if (m_head >= m_size)
            m_head = 0;

        m_count.fetch_add(1, std::memory_order_release);
        return itemPtr;
    }

    TYPE pop()
    {
        if (!length())
        {
            assert(false);
            return m_buffer[m_tail];
        }
        TYPE c = m_buffer[m_tail++];
        if (m_tail >= m_size)
            m_tail = 0;

        m_count.fetch_sub(1, std::memory_order_release);
        return c;
    }

    TYPE* indexPtr(int index)
    {
        if (index >= length())
        {
            assert(false);
            return &m_buffer[m_head];
        }
        int offset = m_tail + index;
        if (offset >= m_size)
            offset -= m_size;
        return &m_buffer[offset];
    }

    TYPE index(int index) { return *indexPtr(index); }

    int length() { return m_count.load(std::memory_order_acquire); }
    int space()  { return m_size - m_count.load(std::memory_order_acquire); }

private:
    std::vector<TYPE> m_buffer;
    int m_size;
    int m_head = 0;
    int m_tail = 0;
    std::atomic<int> m_count{0};
};
