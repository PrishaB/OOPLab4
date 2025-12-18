
#include "poly.h"
#include <iostream>
#include <map>
#include <algorithm>
#include <thread>
#include <mutex>
#include <vector>

polynomial::polynomial() {
    terms[0] = 0;
}

void polynomial::clean_zero_terms() {
    auto it = terms.begin();
    while (it != terms.end()) {
        if (it->second == 0) {
            it = terms.erase(it);
        } else {
            ++it;
        }
    }
}

coeff polynomial::get_leading_coeff() const {
    if (terms.empty()) return 0;
    return terms.rbegin()->second;
}

std::vector<std::pair<power, coeff>> polynomial::to_vector() const {
    std::vector<std::pair<power, coeff>> result;
    result.reserve(terms.size());
    for (const auto& term : terms) {
        if (term.second != 0) {
            result.push_back(term);
        }
    }
    return result;
}

polynomial::polynomial(const polynomial &other) : terms(other.terms) {}

polynomial &polynomial::operator=(const polynomial &other) {
    if (this != &other) {
        terms = other.terms;
    }
    return *this;
}

void polynomial::print() const {
    auto canonical = canonical_form();
    if (canonical.empty()) {
        std::cout << "0" << std::endl;
        return;
    }
    
    bool first = true;
    for (const auto& term : canonical) {
        if (!first && term.second > 0) std::cout << " + ";
        else if (!first && term.second < 0) std::cout << " - ";
        else if (term.second < 0) std::cout << "-";
        
        int coeff = std::abs(term.second);
        if (term.first == 0) {
            std::cout << coeff;
        } else if (term.first == 1) {
            if (coeff == 1) std::cout << "x";
            else std::cout << coeff << "x";
        } else {
            if (coeff == 1) std::cout << "x^" << term.first;
            else std::cout << coeff << "x^" << term.first;
        }
        first = false;
    }
    std::cout << std::endl;
}

size_t polynomial::find_degree_of() {
    clean_zero_terms();
    
    if (terms.empty()) {
        terms[0] = 0;
        return 0;
    }
    
    return terms.rbegin()->first;
}

std::vector<std::pair<power, coeff>> polynomial::canonical_form() const {
    std::vector<std::pair<power, coeff>> result;
    result.reserve(terms.size());
    
    bool has_nonzero = false;
    for (auto it = terms.rbegin(); it != terms.rend(); ++it) {
        if (it->second != 0) {
            result.push_back({it->first, it->second});
            has_nonzero = true;
        }
    }
    
    if (!has_nonzero) {
        return {{0, 0}};
    }
    
    return result;
}

polynomial polynomial::operator+(const polynomial& other) const {
    polynomial result;
    result.terms.clear();
    
    for (const auto& term : terms) {
        result.terms[term.first] = term.second;
    }
    
    for (const auto& term : other.terms) {
        result.terms[term.first] += term.second;
    }
    
    return result;
}

polynomial polynomial::operator+(int value) const {
    polynomial result = *this;
    result.terms[0] += value;
    return result;
}

polynomial operator+(int value, const polynomial& poly) {
    return poly + value;
}

void polynomial::multiply_chunk(const std::vector<std::pair<power, coeff>>& terms1,
                               const std::vector<std::pair<power, coeff>>& terms2,
                               size_t start1, size_t end1,
                               std::map<power, coeff>& result, std::mutex& result_mutex) const {
    std::map<power, coeff> local_result;
    
    for (size_t i = start1; i < end1; ++i) {
        const auto& term1 = terms1[i];
        for (const auto& term2 : terms2) {
            power new_power = term1.first + term2.first;
            coeff new_coeff = term1.second * term2.second;
            local_result[new_power] += new_coeff;
        }
    }
    
    std::lock_guard<std::mutex> lock(result_mutex);
    for (const auto& term : local_result) {
        result[term.first] += term.second;
    }
}

polynomial polynomial::operator*(const polynomial& other) const {
    polynomial result;
    result.terms.clear();
    
    auto vec1 = to_vector();
    auto vec2 = other.to_vector();
    
    size_t size1 = vec1.size();
    size_t size2 = vec2.size();
    
    if (size1 * size2 < THREAD_THRESHOLD * THREAD_THRESHOLD) {
        for (const auto& term1 : vec1) {
            for (const auto& term2 : vec2) {
                power new_power = term1.first + term2.first;
                coeff new_coeff = term1.second * term2.second;
                result.terms[new_power] += new_coeff;
            }
        }
    } else {
        size_t num_threads = std::thread::hardware_concurrency();
        if (num_threads == 0 || num_threads > 8) num_threads = 4;
        
        std::vector<std::thread> threads;
        std::mutex result_mutex;
        size_t chunk_size = (size1 + num_threads - 1) / num_threads;
        
        for (size_t i = 0; i < num_threads; ++i) {
            size_t start = i * chunk_size;
            size_t end = std::min(start + chunk_size, size1);
            
            if (start < size1) {
                threads.emplace_back(&polynomial::multiply_chunk, this, 
                                   std::cref(vec1), std::cref(vec2),
                                   start, end, std::ref(result.terms), std::ref(result_mutex));
            }
        }
        
        for (auto& thread : threads) {
            thread.join();
        }
    }
    
    return result;
}

polynomial polynomial::operator*(int value) const {
    polynomial result;
    result.terms.clear();
    
    if (value == 0) {
        result.terms[0] = 0;
        return result;
    }
    
    for (const auto& term : terms) {
        coeff new_coeff = term.second * value;
        if (new_coeff != 0) {
            result.terms[term.first] = new_coeff;
        }
    }
    
    if (result.terms.empty()) {
        result.terms[0] = 0;
    }
    
    return result;
}

polynomial operator*(int value, const polynomial& poly) {
    return poly * value;
}

polynomial polynomial::operator%(const polynomial& divisor) const {
    polynomial dividend = *this;
    polynomial div = divisor;
    
    dividend.clean_zero_terms();
    div.clean_zero_terms();
    
    if (div.terms.empty() || (div.terms.size() == 1 && div.terms.begin()->second == 0)) {
        return polynomial();
    }
    
    size_t div_degree = div.find_degree_of();
    coeff div_leading = div.get_leading_coeff();
    
    while (!dividend.terms.empty()) {
        size_t dividend_degree = dividend.find_degree_of();
        if (dividend_degree < div_degree) break;
        
        coeff dividend_leading = dividend.get_leading_coeff();
        power quot_power = dividend_degree - div_degree;
        coeff quot_coeff = dividend_leading / div_leading;

        for (const auto& term : div.terms) {
            power new_power = term.first + quot_power;
            dividend.terms[new_power] -= term.second * quot_coeff;
        }
        
        dividend.clean_zero_terms();
    }
    
    if (dividend.terms.empty()) {
        dividend.terms[0] = 0;
    }
    
    return dividend;
}