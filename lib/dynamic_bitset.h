#ifndef SAT_SOLVER_DYNAMIC_BITSET_H_
#define SAT_SOLVER_DYNAMIC_BITSET_H_

//------------------------------
//- dynamic_bitset.h
//------------------------------

#include <cstddef>
#include <ostream>
#include <cstdint>
#include <random>
#include <string>

using bitset_container_t = uint_fast64_t;

namespace sat_solver 
{
    // Implements similar functionality to std::bitset but its size can be defined upon initialisation at runtime
    // Does not support resizing for this application. Current implementation uses an array of 64 bit uints to store data, wasting at most 63 bits
    // Usage of 64 bit uints allows architecture specific bitwise operations to be used most efficiently

    /**
     * @class DynamicBitset
     * @brief Implements similar functionality to std::bitset but has a runtime defined size. Does not support resizing
     * 
     * @details
     * The implementation I have decided on for the solver uses an array of 64 bit uints to store data, wasting at most 63 bits.
     * Usage of 64 bit uints allows architecture specific bitwise operations to be used most efficiently at the expense of potential cache misses
     * Experimenting with templating and different sizes for the bitset's internal datatype may yield better results
     * 
     */
    class DynamicBitset 
    {
    public:
        /**
         * @brief Construct a new Dynamic Bitset object with all bits set to zero
         * 
         * @param numBits Number of bits in the set
         */
        DynamicBitset(size_t numBits);

        /**
         * @brief Construct a new Dynamic Bitset object with bits set or unset randomly and uniformly
         * 
         * @param numBits Number of bits in the set
         * @param seed Random seed for the generator
         */
        DynamicBitset(size_t numBits, long long int seed);

        /**
         * @brief Construct a new Dynamic Bitset object from a bitstring (e.g. "010010")
         * 
         * @param bitString std::string containing only 0s or 1s reprsenting the bitset in big endian order
         */
        DynamicBitset(std::string bitString);
        
        /**
         * @brief Copy constructor for a Dynamic BItset
         * 
         * @param bitSet Bitset to copy 
         */
        DynamicBitset(const DynamicBitset& bitSet);
        
        /**
         * @brief Destroy the Dynamic Bitset object, deallocating the internal array used to store the bit fields
         * 
         */
        ~DynamicBitset();

        // Reading methods
        /**
         * @brief Return the value of the bit at a position
         * 
         * @param pos Position of the bit to test in big endian order
         * @return true if bit set at position
         * @return false otherwise
         */
        bool test(size_t pos);

        /**
         * @brief Returns the disjunction of all bits in the set
         * 
         * @return true if any bit is set
         * @return false otherweise
         */
        bool any();

        /**
         * @brief Returns the conjunction of all bits in the set
         * 
         * @return false if any bit is unset
         * @return true otherwise
         */
        bool all();

        /**
         * @brief Returns the number of bits in the set
         * 
         * @return size_t 
         */
        size_t size();

        // Writing methods
        /**
         * @brief Set a bit at a given position to 1
         * 
         * @param pos Position of bit to set in big endian order
         */
        void set(size_t pos);

        /**
         * @brief Set a bit at a given position to 0
         * 
         * @param pos Position of bit to reset in big endian order
         */
        void reset(size_t pos);

        /**
         * @brief Invert a bit at the given position
         * 
         * @param pos Position of bit to flip in big endian order
         */
        void flip(size_t pos);

        // Operators
        /**
         * @brief Transforms this bitset into the bitwise AND of itself and another operand
         * 
         * @param other Right hand side of conjunction
         * @return DynamicBitset& reference to this
         */
        DynamicBitset& operator&=(const DynamicBitset& other); 

        /**
         * @brief Transforms this bitset into the bitwise OR of itself and another operand
         * 
         * @param other Right hand side of disjunction
         * @return DynamicBitset& reference to this
         */
        DynamicBitset& operator|=(const DynamicBitset& other); 

        /**
         * @brief Transforms this bitset into the bitwise XOR of itself and another operand
         * 
         * @param other Right hand side of xor
         * @return DynamicBitset& reference to this
         */
        DynamicBitset& operator^=(const DynamicBitset& other); 

        /**
         * @brief Transforms this bitset into its negation by flipping all bits. Does NOT create a copy
         * 
         * @return DynamicBitset& reference to this
         */
        DynamicBitset& operator~();

        // Used in two-watched literals to propagate unit clauses
        /**
         * @brief Returns true if EXACTLY one bit is set in the entire bitset
         * 
         * @return true if exactly one bit is true in the bitset
         * @return false otherwise
         */
        bool isPowerOfTwo();

        /**
         * @brief Insert the bitset's string representation to a stream
         * 
         * @details
         * The format of the written string starts with xb, where x is the number of bits in the set. 
         * The bits of the set in big endian order from the leftmost field are then written as 0s or 1s to the stream
         * 
         * @param stream Stream to insert into
         * @param v Object to insert representation of
         * @return std::ostream& Input stream reference
         */
        friend std::ostream& operator<<(std::ostream &stream, DynamicBitset const &v);
    private:
        // Stores the bitset in little endian: bitset[x] = bits[x >> 6] & mask

        /**
         * @brief Number of bits in the bitset
         * 
         */
        size_t n;

        /**
         * @brief Total number of "chunks" in the internal bitfield storage array
         * 
         */
        unsigned char arraySize;

        /**
         * @brief A pointer to a contiguous block of memory storing the bitsets fields
         * 
         */
        bitset_container_t* bits;
    };
}

#endif