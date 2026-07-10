//=============================================================================
//
// file :        bitset.h
//
// copyleft :    Sincrotrone Trieste S.C.p.A.
//               Strada Statale 14 - km 163,5 in AREA Science Park
//               34149 Basovizza, Trieste ITALY
//
//=============================================================================

#ifndef _TRESCONE_BITSET_H
#define _TRESCONE_BITSET_H

#include <string>
#include <bitset>
#include <algorithm>
#include <stdexcept>

namespace Trescone {

template<size_t N> class Bitset : public std::bitset<N>
{
	public:
		Bitset(void);
		Bitset(unsigned long);
		std::string to_hex(void);
		int to_array(bool*, const size_t);
};

template<size_t N> Bitset<N>::Bitset() : std::bitset<N>()
{
}

template<size_t N> Bitset<N>::Bitset(unsigned long val) : std::bitset<N>(val)
{
}

template<size_t N> int Bitset<N>::to_array(bool *array, const size_t array_size)
{
	if ( N > array_size)
		throw std::out_of_range("Boolean array is too little");

	for (unsigned long i=0; i<N; i++)
		array[i] = std::bitset<N>::test(i);

	return N;
}

} // namespace Trescone

#endif	// _TRESCONE_BITSET_H
