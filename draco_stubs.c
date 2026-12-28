/*
 *  Two functions of the C++ library that the solvers do not export, under their
 *  mangled names. A side module gets the rest from the solver.
 */

#include <stddef.h>
#include <stdlib.h>

/* std::__next_prime: the size of a hash table */
size_t next_prime(size_t n) __asm__("_ZNSt3__212__next_primeEm");
size_t next_prime(size_t n)
{
	size_t i;
	if (n <= 2)
		return n ? 2 : 0;
	for (n |= 1;; n += 2)
	{
		for (i = 3; i <= n / i && n % i; i += 2)
			;
		if (i > n / i)
			return n;
	}
}

/* std::string::at: only throws or returns, and Draco reads no text here */
void string_at(void) __asm__("_ZNSt3__212basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE2atEm");
void string_at(void)
{
	abort();
}
