#ifndef POLY_H
#define POLY_H

#include <vector>
#include <utility>
#include <cstddef>
#include <map>
#include <thread>
#include <mutex>

using power = size_t;
using coeff = int;

class polynomial
{
private:
    std::map<power, coeff> terms;
    static const size_t THREAD_THRESHOLD = 50;
    
    void multiply_chunk(const std::vector<std::pair<power, coeff>>& terms1,
                       const std::vector<std::pair<power, coeff>>& terms2,
                       size_t start1, size_t end1,
                       std::map<power, coeff>& result, std::mutex& result_mutex) const;
    void clean_zero_terms();

public:
    /**
     * @brief Construct a new polynomial object that is the number 0 (ie. 0x^0)
     *
     */
    polynomial();

    /**
     * @brief Construct a new polynomial object from an iterator to pairs of <power,coeff>
     *
     * @tparam Iter
     *  An iterator that points to a std::pair<power, coeff>
     * @param begin
     *  The start of the container to copy elements from
     * @param end
     *  The end of the container to copy elements from
     */
    template <typename Iter>
    polynomial(Iter begin, Iter end);

    /**
     * @brief Construct a new polynomial object from an existing polynomial object
     *
     * @param other
     *  The polynomial to copy
     */
    polynomial(const polynomial &other);

    /**
     * @brief Prints the polynomial.
     *
     * Only used for debugging, isn't graded.
     *
     */
    void print() const;

    /**
     * @brief Turn the current polynomial instance into a deep copy of another
     * polynomial
     *
     * @param other
     * The polynomial to copy
     * @return
     * A reference to the copied polynomial
     */
    polynomial &operator=(const polynomial &other);


    // Addition operators
    polynomial operator+(const polynomial& other) const;
    polynomial operator+(int value) const;
    friend polynomial operator+(int value, const polynomial& poly);
    
    // Multiplication operators
    polynomial operator*(const polynomial& other) const;
    polynomial operator*(int value) const;
    friend polynomial operator*(int value, const polynomial& poly);
    
    // Modulo operator
    polynomial operator%(const polynomial& other) const;
    
    size_t find_degree_of();
    
    coeff get_leading_coeff() const;
    
    std::vector<std::pair<power, coeff>> to_vector() const;

    /**
     * @brief Returns a vector that contains the polynomial is canonical form. This
     *        means that the power at index 0 is the largest power in the polynomial,
     *        the power at index 1 is the second largest power, etc.
     *
     *        ie. x^2 + 7x^4 + 1 would be returned as [(4,7),(2,1),(0,1)]
     *
     *        Note: any terms that have a coefficient of zero aren't returned in
     *        in the canonical form, with one exception.
     *        See the above example (there's no x^3 term, so
     *        there's no entry in the vector for x^3)
     *
     *        The only exception to this is the polynomial 0. If your polynomial is
     *        just the constant 0 then you would return a single entry of [(0,0)]
     *
     *        ie. y = 0 would be returned as [(0,0)]
     *
     * @return std::vector<std::pair<power, coeff>>
     *  A vector of pairs representing the canonical form of the polynomial
     */
    std::vector<std::pair<power, coeff>> canonical_form() const;
};

template <typename Iter>
polynomial::polynomial(Iter begin, Iter end) {
    for (auto it = begin; it != end; ++it) {
        terms[it->first] += it->second;
    }
    if (terms.empty()) {
        terms[0] = 0;
    }
}

#endif