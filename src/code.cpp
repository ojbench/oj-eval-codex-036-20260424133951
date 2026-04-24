#include <vector>
#include <cstring>
#include <cstdint>
#include <iostream>
#include <algorithm>
#include <string>

struct dynamic_bitset {
    using u64 = std::uint64_t;

    dynamic_bitset() = default;
    ~dynamic_bitset() = default;
    dynamic_bitset(const dynamic_bitset&) = default;
    dynamic_bitset& operator=(const dynamic_bitset&) = default;

    explicit dynamic_bitset(std::size_t n) { resize_zero(n); }

    explicit dynamic_bitset(const std::string &str) {
        resize_zero(str.size());
        for (std::size_t i = 0; i < str.size(); ++i) {
            if (str[i] == '1') set(i, true);
        }
    }

    bool operator[](std::size_t n) const {
        if (n >= nbits) return false;
        std::size_t idx = n >> 6;
        std::size_t off = n & 63;
        return (data[idx] >> off) & 1ULL;
    }

    dynamic_bitset &set(std::size_t n, bool val = true) {
        if (n >= nbits) return *this;
        std::size_t idx = n >> 6;
        std::size_t off = n & 63;
        u64 mask = (1ULL << off);
        if (val) data[idx] |= mask; else data[idx] &= ~mask;
        return *this;
    }

    dynamic_bitset &push_back(bool val) {
        std::size_t new_n = nbits + 1;
        ensure_bits(new_n);
        nbits = new_n;
        if (val) set(nbits - 1, true);
        trim_unused();
        return *this;
    }

    bool none() const {
        if (nbits == 0) return true;
        std::size_t blocks = data.size();
        for (std::size_t i = 0; i + 1 < blocks; ++i) if (data[i] != 0ULL) return false;
        u64 last = data.back();
        u64 mask = last_mask();
        return (last & mask) == 0ULL;
    }

    bool all() const {
        if (nbits == 0) return true;
        std::size_t blocks = data.size();
        for (std::size_t i = 0; i + 1 < blocks; ++i) {
            if (data[i] != ~0ULL) return false;
        }
        u64 mask = last_mask();
        u64 last = data.back();
        return (last & mask) == mask;
    }

    std::size_t size() const { return nbits; }

    dynamic_bitset &operator|=(const dynamic_bitset &other) {
        std::size_t common_bits = std::min(nbits, other.nbits);
        std::size_t full_blocks = common_bits >> 6;
        std::size_t rem = common_bits & 63U;
        for (std::size_t i = 0; i < full_blocks; ++i) data[i] |= other.data[i];
        if (rem) {
            u64 mask = (rem == 64 ? ~0ULL : ((1ULL << rem) - 1ULL));
            std::size_t i = full_blocks;
            u64 a = data[i];
            u64 b = other.data[i];
            data[i] = (a & ~mask) | ((a & mask) | (b & mask));
        }
        trim_unused();
        return *this;
    }

    dynamic_bitset &operator&=(const dynamic_bitset &other) {
        std::size_t common_bits = std::min(nbits, other.nbits);
        std::size_t full_blocks = common_bits >> 6;
        std::size_t rem = common_bits & 63U;
        for (std::size_t i = 0; i < full_blocks; ++i) data[i] &= other.data[i];
        if (rem) {
            u64 mask = (rem == 64 ? ~0ULL : ((1ULL << rem) - 1ULL));
            std::size_t i = full_blocks;
            u64 a = data[i];
            u64 b = other.data[i];
            data[i] = (a & ~mask) | ((a & mask) & (b & mask));
        }
        trim_unused();
        return *this;
    }

    dynamic_bitset &operator^=(const dynamic_bitset &other) {
        std::size_t common_bits = std::min(nbits, other.nbits);
        std::size_t full_blocks = common_bits >> 6;
        std::size_t rem = common_bits & 63U;
        for (std::size_t i = 0; i < full_blocks; ++i) data[i] ^= other.data[i];
        if (rem) {
            u64 mask = (rem == 64 ? ~0ULL : ((1ULL << rem) - 1ULL));
            std::size_t i = full_blocks;
            u64 a = data[i];
            u64 b = other.data[i];
            data[i] = (a & ~mask) | ((a & mask) ^ (b & mask));
        }
        trim_unused();
        return *this;
    }

    dynamic_bitset &operator<<=(std::size_t n) {
        if (n == 0 || nbits == 0) return *this;
        // Implement via temp for simplicity and correctness
        return slow_shift_left(n);
    }

    dynamic_bitset &operator>>=(std::size_t n) {
        if (n == 0) return *this;
        if (n >= nbits) {
            nbits = 0;
            data.clear();
            return *this;
        }
        return slow_shift_right(n);
    }

    dynamic_bitset &set() {
        if (nbits == 0) return *this;
        std::fill(data.begin(), data.end(), ~0ULL);
        data.back() &= last_mask();
        return *this;
    }

    dynamic_bitset &flip() {
        for (auto &x : data) x = ~x;
        if (!data.empty()) data.back() &= last_mask();
        return *this;
    }

    dynamic_bitset &reset() {
        for (auto &x : data) x = 0ULL;
        return *this;
    }

    std::string to_string() const {
        std::string s;
        s.reserve(nbits);
        for (std::size_t i = 0; i < nbits; ++i) s.push_back((*this)[i] ? '1' : '0');
        return s;
    }

private:
    std::vector<u64> data;
    std::size_t nbits{0};

    void ensure_bits(std::size_t n) {
        std::size_t need_blocks = (n + 63) >> 6;
        if (need_blocks > data.size()) data.resize(need_blocks, 0ULL);
    }

    void resize_zero(std::size_t n) {
        nbits = n;
        data.assign((nbits + 63) >> 6, 0ULL);
    }

    u64 last_mask() const {
        if (nbits == 0) return 0ULL;
        std::size_t r = nbits & 63U;
        if (r == 0) return ~0ULL;
        return (1ULL << r) - 1ULL;
    }

    void trim_unused() {
        if (data.empty()) return;
        data.back() &= last_mask();
    }

    dynamic_bitset &slow_shift_left(std::size_t n) {
        std::size_t old_n = nbits;
        std::vector<u64> old_data = data;
        nbits = old_n + n;
        data.assign((nbits + 63) >> 6, 0ULL);
        for (std::size_t i = 0; i < old_n; ++i) {
            if ((old_data[i >> 6] >> (i & 63)) & 1ULL) {
                std::size_t j = i + n;
                data[j >> 6] |= (1ULL << (j & 63));
            }
        }
        return *this;
    }

    dynamic_bitset &slow_shift_right(std::size_t n) {
        std::size_t old_n = nbits;
        if (n >= old_n) {
            nbits = 0;
            data.clear();
            return *this;
        }
        std::vector<u64> old_data = data;
        nbits = old_n - n;
        data.assign((nbits + 63) >> 6, 0ULL);
        for (std::size_t i = n; i < old_n; ++i) {
            if ((old_data[i >> 6] >> (i & 63)) & 1ULL) {
                std::size_t j = i - n;
                data[j >> 6] |= (1ULL << (j & 63));
            }
        }
        trim_unused();
        return *this;
    }
};

static dynamic_bitset* pick(char id, dynamic_bitset &a, dynamic_bitset &b) {
    return (id == 'a' || id == 'A') ? &a : &b;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    dynamic_bitset a, b;

    std::string token;
    long long Q = -1;
    if (!(std::cin >> token)) return 0;
    bool first_was_count = false;
    auto isnum = [](const std::string& s){
        if (s.empty()) return false;
        for (char c : s) if (!(c >= '0' && c <= '9')) return false;
        return true;
    };
    if (isnum(token)) { Q = std::stoll(token); first_was_count = true; }

    auto process = [&](const std::string &cmd)->bool{
        if (cmd == "init") {
            char id; std::size_t n; if (!(std::cin >> id >> n)) return false; auto *p = pick(id,a,b); *p = dynamic_bitset(n); return true;
        } else if (cmd == "initstr") {
            char id; std::string s; if (!(std::cin >> id >> s)) return false; auto *p = pick(id,a,b); *p = dynamic_bitset(s); return true;
        } else if (cmd == "get" || cmd == "at") {
            char id; std::size_t i; if (!(std::cin >> id >> i)) return false; auto *p = pick(id,a,b); std::cout << ((*p)[i] ? 1 : 0) << '\n'; return true;
        } else if (cmd == "set") {
            char id; std::size_t i; int v=1; if (!(std::cin >> id >> i)) return false; if (std::cin.peek()==' '||std::cin.peek()=='\t') { if (!(std::cin >> v)) v=1; }
            auto *p = pick(id,a,b); p->set(i, v!=0); return true;
        } else if (cmd == "push" || cmd == "push_back") {
            char id; int v; if (!(std::cin >> id >> v)) return false; auto *p = pick(id,a,b); p->push_back(v!=0); return true;
        } else if (cmd == "none") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); std::cout << (p->none() ? "true" : "false") << '\n'; return true;
        } else if (cmd == "all") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); std::cout << (p->all() ? "true" : "false") << '\n'; return true;
        } else if (cmd == "size") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); std::cout << p->size() << '\n'; return true;
        } else if (cmd == "or" || cmd == "|=") {
            char x,y; if (!(std::cin >> x >> y)) return false; auto *px = pick(x,a,b); auto *py = pick(y,a,b); (*px) |= (*py); return true;
        } else if (cmd == "and" || cmd == "&=") {
            char x,y; if (!(std::cin >> x >> y)) return false; auto *px = pick(x,a,b); auto *py = pick(y,a,b); (*px) &= (*py); return true;
        } else if (cmd == "xor" || cmd == "^=") {
            char x,y; if (!(std::cin >> x >> y)) return false; auto *px = pick(x,a,b); auto *py = pick(y,a,b); (*px) ^= (*py); return true;
        } else if (cmd == "shl" || cmd == "<<=") {
            char id; std::size_t n; if (!(std::cin >> id >> n)) return false; auto *p = pick(id,a,b); (*p) <<= n; return true;
        } else if (cmd == "shr" || cmd == ">>=") {
            char id; std::size_t n; if (!(std::cin >> id >> n)) return false; auto *p = pick(id,a,b); (*p) >>= n; return true;
        } else if (cmd == "setall") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); p->set(); return true;
        } else if (cmd == "flip") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); p->flip(); return true;
        } else if (cmd == "reset") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); p->reset(); return true;
        } else if (cmd == "print") {
            char id; if (!(std::cin >> id)) return false; auto *p = pick(id,a,b); std::cout << p->to_string() << '\n'; return true;
        }
        return false;
    };

    if (first_was_count) {
        for (long long i = 0; i < Q; ++i) {
            std::string cmd; if (!(std::cin >> cmd)) break; if (!process(cmd)) break; }
    } else {
        if (!process(token)) return 0;
        std::string cmd; while (std::cin >> cmd) { if (!process(cmd)) break; }
    }

    return 0;
}
