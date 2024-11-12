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

    // Random bitset constructor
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

    // From string constructor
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

    // Delete the bits array upon destruction
    DynamicBitset::~DynamicBitset()
    {
        delete[] bits;
    }

    // Returns the bit at pos, so implement by finding container uint64 and masking
    bool DynamicBitset::test(size_t pos)
    {
        // TODO: Currently checks for memory safety: Can potentially remove if I'm sure of proposition length
        // if (pos >= n) throw std::out_of_range("Bit index out of range");

        uint64_t container = bits[pos >> 6];
        uint64_t mask = 1ULL << (pos % 64); // Speed of this operation is relying on CISC... Hopefully mod operation exists otherwise I'd be better off rotating

        return container & mask;
    }

    // Returns the disjunction of all the bits in the set
    bool DynamicBitset::any()
    {
        // arraySize between 0-256 so can use unsigned char for iteration
        for (unsigned char i = 0; i < arraySize; i++)
        {
            if (bits[i]) return true; 
        }
        return false;
    }

    // Returns the conjunction of all the bits in the set
    bool DynamicBitset::all()
    {
        // arraySize between 0-256 so can use unsigned char for iteration
        for (unsigned char i = 0; i < arraySize - 1; i++)
            if (bits[i] != UINT64_MAX) return false;

        // TODO: Can I cache this?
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

    // Set bit at pos to true
    void DynamicBitset::set(size_t pos)
    {
        // TODO: Currently checks for memory safety: Can potentially remove if I'm sure of proposition length
        // if (pos >= n) throw std::out_of_range("Bit index out of range");

        uint64_t* p_container = bits + (pos >> 6);

        uint64_t mask = 1ULL << (pos % 64);
        *p_container |= mask; // A | 1 = 1, A | 0 = A. Therefore bitwise or works for setting
    }

    // Set bit at pos to false
    void DynamicBitset::reset(size_t pos)
    {
        // TODO: Currently checks for memory safety: Can potentially remove if I'm sure of proposition length
        // if (pos >= n) throw std::out_of_range("Bit index out of range");

        uint64_t* p_container = bits + (pos >> 6);
        uint64_t mask = 1ULL << (pos % 64);
        *p_container &= ~mask; // A & 1 = A, A & 0 = 0. Therefore invert the mask and bitwise and to reset
    }

    // Toggle bit at pos
    void DynamicBitset::flip(size_t pos)
    {
        // TODO: Currently checks for memory safety: Can potentially remove if I'm sure of proposition length
        // if (pos >= n) throw std::out_of_range("Bit index out of range");

        uint64_t* p_container = bits + (pos >> 6);
        uint64_t mask = 1ULL << (pos % 64);
        *p_container ^= mask; // 0 ^ 1 = 1, 1 ^ 1 = 0. Therefore A ^ 1 = ~A so bitwise xor
    }

    // Bitwise operations: All follow same form
    DynamicBitset& DynamicBitset::operator&=(const DynamicBitset& other) 
    {
        if (arraySize != other.arraySize) throw std::invalid_argument("Mismatch in number of bits in bitwise AND");
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] &= other.bits[i];
        }
        return *this;
    }

    DynamicBitset& DynamicBitset::operator|=(const DynamicBitset& other) 
    {
        if (arraySize != other.arraySize) throw std::invalid_argument("Mismatch in number of bits in bitwise OR");
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] |= other.bits[i];
        }
        return *this;
    }

    DynamicBitset& DynamicBitset::operator^=(const DynamicBitset& other) 
    {
        if (arraySize != other.arraySize) throw std::invalid_argument("Mismatch in number of bits in bitwise XOR");
        for (unsigned char i = 0; i < arraySize; i++)
        {
            bits[i] ^= other.bits[i];
        }
        return *this;
    }

    // Unary not: Just run unary not on the uint64s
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
                if (powerOfTwoFound) return false;
                powerOfTwoFound = true;
            }
            else return false;
        }

        return powerOfTwoFound;
    }

    // Overriding printing: A bitset of 5 bits 0, 1, 0, 1, 0 should print "5'b01010"
    std::ostream& operator<<(std::ostream &stream, DynamicBitset const &v)
    {
        stream << v.n << "'b";
        // Using bitsets for fast uint64_t to binary string, print out the contents

        for (unsigned int i = 0; i < v.arraySize - 1; i++) 
        {
            std::string bitString = std::bitset<64>(v.bits[i]).to_string();
            std::reverse(bitString.begin(), bitString.end());
            stream << bitString;
        }

        // For the last chunk, we want to mask out the top unused bits. e.g. for bitset of 16, 64-16 go unused so don't display
        // TODO: Erases 64 completely
        std::string last;
        last = std::bitset<64>(v.bits[v.arraySize - 1]).to_string().erase(0, 64 - (v.n % 64));
        std::reverse(last.begin(), last.end());
        // Remove the first 64 - n % 64 characters
        stream << last;

        return stream;
    }
}