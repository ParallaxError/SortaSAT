//------------------------------
//- dynamic_bitset.cpp
//------------------------------

#include "dynamic_bitset.h"
#include <stdexcept>
#include <bitset>
#include <cmath>
#include <climits>
#include <string>
#include <cstring>
#include <algorithm>
#include <sstream>

namespace sat_solver 
{
    DynamicBitset::DynamicBitset(size_t numBits) 
    {
        n = numBits;
        // Allocate n / 64 uint64_ts to encode the bitset
        arraySize = (numBits + 63) >> 6; // >> 6 equivalent to division by 64
        bits = new uint64_t[arraySize](); // Brackets on new zeroes memory... interesting
    }

    DynamicBitset::DynamicBitset(size_t numBits, long long int seed) 
    {
        n = numBits;
        arraySize = (numBits + 63) >> 6;
        bits = new uint64_t[arraySize]; 

        // https://stackoverflow.com/questions/21096015/how-to-generate-64-bit-random-numbers
        // https://en.cppreference.com/w/cpp/numeric/random/mersenne_twister_engine
        std::mt19937_64 e2(seed);
        std::uniform_int_distribution<long long int> dist(0, INT_MAX);

        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] = dist(e2);
        }
    }

    DynamicBitset::DynamicBitset(std::string bitString)
    {
        n = bitString.size();
        arraySize = (n + 63) >> 6;
        bits = new uint64_t[arraySize]();

        // Iterate over string and set bits
        for (size_t i = 0; i < n; i++)
        {
            if (bitString[i] == '0') reset(i);
            else if (bitString[i] == '1') set(i);
            else throw std::invalid_argument("Character not in {0, 1} present in bit string");
        }
    }

    DynamicBitset::DynamicBitset(const DynamicBitset& bitSet)
    {
        n = bitSet.n;
        arraySize = bitSet.arraySize;

        // Just need to copy over bits
        bits = new uint64_t[arraySize];
        std::memcpy(bits, bitSet.bits, sizeof(uint64_t) * arraySize);
    }

    DynamicBitset::~DynamicBitset()
    {
        delete[] bits;
    }

    bool DynamicBitset::test(size_t pos)
    {
        // Bits are stored in little endian in the chunks. Chunk containing bit at pos can be found with shifting
        uint64_t container = bits[pos >> 6];

        // Obtain a mask with the only bit set being the one at the position of the desired bit, then take the bitwise and of the two
        uint64_t mask = 1ULL << (pos % 64); // Speed of this operation is relying on CISC... Hopefully mod operation exists otherwise I'd be better off rotating

        return container & mask;
    }

    bool DynamicBitset::any()
    {
        // arraySize between 0-256 so can use unsigned char for iteration
        for (unsigned char i = 0; i < arraySize; i++)
        {
            if (bits[i]) return true; 
        }
        return false;
    }

    bool DynamicBitset::all()
    {
        // arraySize between 0-256 so can use unsigned char for iteration
        for (unsigned char i = 0; i < arraySize - 1; i++)
            if (bits[i] != UINT64_MAX) return false;

        // Condition is required to mask the unused bits iff n is not a multiple of 64, otherwise this logic will always set bits high
        if ((n % 64) != 0)
        {
            // Apply mask to set bits to 1 
            uint64_t mask = (1ULL << (n % 64)) - 1ULL;
            mask = ~mask;
            // Bitwise or
            if ((bits[arraySize - 1] | mask) != UINT64_MAX) return false;
        } 
        else
        {
            if (bits[arraySize - 1] != UINT64_MAX) return false; 
        }

        return true;
    }

    size_t DynamicBitset::size()
    {
        return n;
    }

    void DynamicBitset::set(size_t pos)
    {
        uint64_t* p_container = bits + (pos >> 6);

        uint64_t mask = 1ULL << (pos % 64);
        *p_container |= mask; // A | 1 = 1, A | 0 = A. Therefore bitwise or works for setting
    }

    void DynamicBitset::reset(size_t pos)
    {
        uint64_t* p_container = bits + (pos >> 6);
        uint64_t mask = 1ULL << (pos % 64);
        *p_container &= ~mask; // A & 1 = A, A & 0 = 0. Therefore invert the mask and bitwise and to reset
    }

    void DynamicBitset::flip(size_t pos)
    {
        uint64_t* p_container = bits + (pos >> 6);
        uint64_t mask = 1ULL << (pos % 64);
        *p_container ^= mask; // 0 ^ 1 = 1, 1 ^ 1 = 0. Therefore A ^ 1 = ~A so bitwise xor
    }

    DynamicBitset& DynamicBitset::operator&=(const DynamicBitset& other) 
    {
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] &= other.bits[i];
        }
        return *this;
    }

    DynamicBitset& DynamicBitset::operator|=(const DynamicBitset& other) 
    {
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] |= other.bits[i];
        }
        return *this;
    }

    DynamicBitset& DynamicBitset::operator^=(const DynamicBitset& other) 
    {
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] ^= other.bits[i];
        }
        return *this;
    }

    DynamicBitset& DynamicBitset::operator~() 
    {
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] = ~bits[i];
        }
        return *this;
    }

    bool DynamicBitset::isPowerOfTwo()
    {
        // Exactly one of the bitsets in container must be a power of two
        bool powerOfTwoFound = false;
        for (unsigned char i = 0; i < arraySize; i++)
        {
            uint64_t container = bits[i];
            if (!(container & (container-1)))
            {
                // Since the bitwise and of any number which is 2^n and that -1 will give 0, if this passes its either that number or zero
                if (!container) continue;
                if (powerOfTwoFound) return false; // If two of the chunks are powers of two, the entire bitset isn't. Therefore return false
                powerOfTwoFound = true;
            }
            else return false;
        }

        return powerOfTwoFound;
    }

    std::ostream& operator<<(std::ostream &stream, DynamicBitset const &v)
    {
        stream << v.n << "'b";
        // Using bitsets for fast T to binary string, print out the contents

        for (unsigned int i = 0; i < v.arraySize - 1; i++) 
        {
            std::string bitString = std::bitset<64>(v.bits[i]).to_string();
            std::reverse(bitString.begin(), bitString.end());
            stream << bitString;
        }

        // For the last chunk, we want to mask out the top unused bits. e.g. for bitset of 16, sizeof(T)-16 go unused so don't display
        std::string last;
        last = std::bitset<64>(v.bits[v.arraySize - 1]).to_string().erase(0, 64 - (v.n % 64));
        std::reverse(last.begin(), last.end());
        // Remove the first sizeof(T) - n % sizeof(T) characters
        stream << last;

        return stream;
    }
}