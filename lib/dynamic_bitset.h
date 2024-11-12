#ifndef SAT_SOLVER_DYNAMIC_BITSET_H_
#define SAT_SOLVER_DYNAMIC_BITSET_H_

//------------------------------
//- dynamic_bitset.h
//------------------------------

#include <cstddef>
#include <ostream>
#include <stdint.h>
#include <random>
#include <string>

namespace sat_solver 
{
    // Implements similar functionality to std::bitset but its size can be defined upon initialisation at runtime
    // Does not support resizing for this application. Current implementation uses an array of 64 bit uints to store data, wasting at most 63 bits
    // Usage of 64 bit uints allows architecture specific bitwise operations to be used most efficiently
    class DynamicBitset 
    {
    public:
        DynamicBitset(size_t numBits);
        // Every bit in the set is randomly 0 or 1, uniform and independent random clause/interpretation
        DynamicBitset(size_t numBits, long long int seed);
        // Generate bitset from string with characters 0 and 1 in big endian order
        DynamicBitset(std::string bitString);
        // Copy constructor
        DynamicBitset(const DynamicBitset& bitSet);
        // Destructor should just delete bits array
        ~DynamicBitset();

        // Reading methods
        bool test(size_t pos);
        bool any();
        bool all();
        size_t size();

        // Writing methods
        void set(size_t pos);
        void reset(size_t pos);
        void flip(size_t pos);

        // Operators
        DynamicBitset& operator&=(const DynamicBitset& other); 
        DynamicBitset& operator|=(const DynamicBitset& other); 
        DynamicBitset& operator^=(const DynamicBitset& other); 
        DynamicBitset& operator~();

        // Used in two-watched literals to propagate unit clauses
        bool isPowerOfTwo();

        // Override printing for debug reasons
        friend std::ostream& operator<<(std::ostream &stream, DynamicBitset const &v);
    private:
        // Stores the bitset in little endian: bitset[x] = bits[x >> 6] & mask
        size_t n;
        unsigned char arraySize;
        uint64_t* bits;
    };
}

#endif