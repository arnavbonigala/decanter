#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <algorithm>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>

static FILE* lg;
#define L(...) (std::fprintf(lg, __VA_ARGS__), std::fputc('\n', lg))

static int live, dtors;
struct Probe {
    int id;
    explicit Probe(int i) : id(i) { live++; }
    ~Probe() { live--; dtors++; }
};
struct MyError : std::runtime_error {
    int code;
    MyError(const char* m, int c) : std::runtime_error(m), code(c) {}
};
struct Base { virtual ~Base() {} virtual int v() { return 1; } };
struct Derived : Base { int v() override { return 2; } };
struct Throws { Probe p{ 9 }; Throws() { throw std::logic_error("ctor"); } };

static int deep(int n) {
    Probe p(n);
    if (!n) throw MyError("deep", 77);
    return deep(n - 1) + 1;
}
static void rethrower() {
    try { throw std::out_of_range("inner"); }
    catch (...) { throw; }
}
static int noexcept_path() noexcept { return 5; }

static void test_basic() {
    try { throw 42; } catch (int v) { L("int caught %d", v); }
    try { throw std::string("str"); } catch (const std::string& s) { L("string caught '%s'", s.c_str()); }
    try { throw MyError("mine", 3); }
    catch (const std::exception& e) { L("base caught '%s' code %d", e.what(), dynamic_cast<const MyError&>(e).code); }
    try { deep(5); } catch (MyError& e) { L("deep caught code %d live %d dtors %d", e.code, live, dtors); }
    try { rethrower(); } catch (const std::out_of_range& e) { L("rethrow '%s'", e.what()); }
    try { Throws t; } catch (const std::logic_error& e) { L("ctor throw '%s' live %d", e.what(), live); }
    try { throw Derived(); } catch (Base& b) { L("polymorphic %d", b.v()); }
    try { try { throw 1; } catch (int) { throw 2.5; } } catch (double d) { L("nested %.1f", d); }
    try { std::vector<int> v(3); (void)v.at(10); } catch (const std::out_of_range&) { L("vector at throws 1"); }
    int caught = 0;
    for (int i = 0; i < 1000; i++) { try { if (i % 3 == 0) throw i; } catch (int) { caught++; } }
    L("loop caught %d", caught);
    std::exception_ptr ep;
    try { throw std::runtime_error("stored"); } catch (...) { ep = std::current_exception(); }
    try { std::rethrow_exception(ep); } catch (const std::runtime_error& e) { L("exception_ptr '%s'", e.what()); }
    L("noexcept %d", noexcept_path());
}

static void test_stl() {
    std::vector<std::string> v = { "pear", "apple", "fig" };
    std::sort(v.begin(), v.end());
    L("sorted %s %s %s", v[0].c_str(), v[1].c_str(), v[2].c_str());
    std::map<std::string, int> m;
    for (auto& s : v) m[s] = (int)s.size();
    L("map apple %d size %d", m["apple"], (int)m.size());
    auto up = std::make_unique<Probe>(1);
    auto sp = std::make_shared<Probe>(2);
    std::shared_ptr<Probe> sp2 = sp;
    L("shared use %d live %d", (int)sp.use_count(), live);
    up.reset();
    sp.reset();
    sp2.reset();
    L("smart released live %d", live);
    std::function<int(int)> f = [k = 3](int x) { return x * k; };
    L("function %d", f(7));
    std::string s = "hello";
    s += " world";
    s.replace(0, 5, "HELLO");
    L("string '%s' find %d", s.c_str(), (int)s.find("world"));
}

static void test_threads() {
    std::atomic<int> sum{ 0 };
    std::mutex mu;
    int guarded = 0;
    std::vector<std::thread> ts;
    for (int i = 0; i < 4; i++)
        ts.emplace_back([&, i] {
            for (int k = 0; k < 1000; k++) { sum += i; std::lock_guard<std::mutex> g(mu); guarded++; }
            try { throw i; } catch (int) {}
        });
    for (auto& t : ts) t.join();
    L("threads sum %d guarded %d", sum.load(), guarded);
}

int main() {
    lg = std::fopen("x32.log", "w");
    L("== exceptions");
    test_basic();
    L("== stl");
    test_stl();
    L("== threads");
    test_threads();
    L("== done");
    std::fclose(lg);
    return 0;
}
