#pragma once

#include <iterator>
#include <godot_cpp/core/error_macros.hpp>

template<typename iterator_type, typename reference_type>
class LoopIterator : public std::iterator<std::input_iterator_tag, iterator_type> {
private:
    iterator_type iterator, begin, end;

public:
    LoopIterator(iterator_type iterator, iterator_type begin, iterator_type end) :
        iterator(iterator == end ? begin : iterator), begin(begin), end(end) {
        CRASH_COND_MSG(begin == end, "Cannot have a loop iterator with the starting iterator being equal to the ending one.");
    }

    LoopIterator &operator++() {
        iterator++;

        if (iterator == end) {
            iterator = begin;
        }

        return *this;
    }

    LoopIterator operator++(int) {
        LoopIterator return_value = *this;
        ++(*this);
        return return_value;
    }

    LoopIterator &operator--() {
        if (iterator == begin) {
            iterator = end;
        }

        iterator--;
        return *this;
    }

    LoopIterator operator--(int) {
        LoopIterator return_value = *this;
        --(*this);
        return return_value;
    }

    bool operator==(iterator_type other) const {
        return iterator == other;
    }

    bool operator==(LoopIterator other) const {
        return other == iterator;
    }

    bool operator!=(iterator_type other) const {
        return iterator != other;
    }

    bool operator!=(LoopIterator other) const {
        return other != iterator;
    }
    
    reference_type operator*() const {
        return *iterator;
    }

    operator iterator_type() const {
        return iterator;
    }

    iterator_type get_iterator() const {
        return iterator;
    }

    static iterator_type next_for(iterator_type iterator, iterator_type begin, iterator_type end) {
        return iterator == end ? begin : ++iterator;
    }

    static iterator_type previous_for(iterator_type iterator, iterator_type begin, iterator_type end) {
        return --(iterator == begin ? end : iterator);
    }

    static iterator_type loop_if_possible(iterator_type iterator, iterator_type begin, iterator_type end) {
        return iterator == end ? begin : iterator;
    }
};
