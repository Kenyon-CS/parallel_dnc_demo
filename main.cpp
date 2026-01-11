#include <algorithm>
#include <chrono>
#include <future>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

using Clock = std::chrono::high_resolution_clock;

// Merge A[lo..mid) and A[mid..hi) using aux, then copy back into A.
static void merge_range(std::vector<int>& A, std::vector<int>& aux, int lo, int mid, int hi) {
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (A[i] <= A[j]) aux[k++] = A[i++]; // <= keeps stability
        else              aux[k++] = A[j++];
    }
    while (i < mid) aux[k++] = A[i++];
    while (j < hi)  aux[k++] = A[j++];
    for (int t = lo; t < hi; ++t) A[t] = aux[t];
}

static void mergesort_seq(std::vector<int>& A, std::vector<int>& aux, int lo, int hi) {
    if (hi - lo <= 1) return;
    int mid = lo + (hi - lo) / 2;
    mergesort_seq(A, aux, lo, mid);
    mergesort_seq(A, aux, mid, hi);
    merge_range(A, aux, lo, mid, hi);
}

// Parallel merge sort (fork–join) with both:
//  - cutoff_size: don't spawn below this subproblem size
//  - max_depth:  don't spawn beyond this recursion depth
static void mergesort_par(std::vector<int>& A, std::vector<int>& aux, int lo, int hi,
                          int cutoff_size, int depth, int max_depth) {
    if (hi - lo <= 1) return;

    if ((hi - lo) < cutoff_size || depth >= max_depth) {
        mergesort_seq(A, aux, lo, hi);
        return;
    }

    int mid = lo + (hi - lo) / 2;

    auto left = std::async(std::launch::async, [&] {
        mergesort_par(A, aux, lo, mid, cutoff_size, depth + 1, max_depth);
    });
    mergesort_par(A, aux, mid, hi, cutoff_size, depth + 1, max_depth);
    left.get();

    // Merge is sequential here (Amdahl's Law discussion point)
    merge_range(A, aux, lo, mid, hi);
}

static bool is_sorted_non_decreasing(const std::vector<int>& A) {
    for (size_t i = 1; i < A.size(); ++i)
        if (A[i - 1] > A[i]) return false;
    return true;
}

static void usage(const char* prog) {
    std::cerr
        << "Usage:\n"
        << "  " << prog << " N mode [cutoff]\n\n"
        << "  N      number of integers (e.g., 5000000)\n"
        << "  mode   seq | par\n"
        << "  cutoff optional; stop spawning tasks below this size (default 50000)\n\n"
        << "Examples:\n"
        << "  " << prog << " 5000000 seq\n"
        << "  " << prog << " 5000000 par 50000\n"
        << "  " << prog << " 5000000 par 2000   # often slower (too many tiny tasks)\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        usage(argv[0]);
        return 1;
    }

    const size_t N = static_cast<size_t>(std::stoull(argv[1]));
    const std::string mode = argv[2];
    int cutoff = 50000;
    if (argc >= 4) cutoff = std::stoi(argv[3]);
    if (cutoff < 2) cutoff = 2;

    std::vector<int> A(N);
    std::vector<int> aux(N);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(1, 1'000'000);
    for (size_t i = 0; i < N; ++i) A[i] = dist(rng);

    const unsigned hc = std::max(1u, std::thread::hardware_concurrency());
    const int max_depth = static_cast<int>(std::ceil(std::log2(hc))) + 1;

    std::cout << "N=" << N
              << " mode=" << mode
              << " cutoff=" << cutoff
              << " hw_threads=" << hc
              << " max_depth=" << max_depth
              << "\n";

    auto start = Clock::now();

    if (mode == "seq") {
        mergesort_seq(A, aux, 0, static_cast<int>(A.size()));
    } else if (mode == "par") {
        mergesort_par(A, aux, 0, static_cast<int>(A.size()), cutoff, 0, max_depth);
    } else {
        std::cerr << "Unknown mode: " << mode << "\n";
        usage(argv[0]);
        return 1;
    }

    auto end = Clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << "Time(ms)=" << ms << "\n";
    std::cout << "Sorted=" << (is_sorted_non_decreasing(A) ? "true" : "false") << "\n";

    long long checksum = 0;
    for (size_t i = 0; i < std::min<size_t>(N, 1000); ++i) checksum += A[i];
    std::cout << "Checksum(first1000)=" << checksum << "\n";

    return 0;
}
