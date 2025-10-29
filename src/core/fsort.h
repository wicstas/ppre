#pragma once
#include <cstdint>
#include <utility>
#include <cstring>
#include <cassert>
#include <vector>
#include <span>
#include <bit>

#include <tbb/parallel_for.h>
#include <tbb/parallel_sort.h>
#include <tbb/parallel_scan.h>

void sort(std::span<uint32_t> v) {
  constexpr int cluster_width = 8;
  constexpr int bucket_count = 1 << cluster_width;
  constexpr uint32_t bitmask = (1 << cluster_width) - 1;
  auto bucket_storage = std::vector<uint32_t>(v.size());
  auto bucket = std::span<uint32_t>(bucket_storage);
  uint32_t pointers[bucket_count];

  int b_end = 0;
  for (auto x : v)
    if (x) b_end = std::max(b_end, 32 - std::countl_zero(x));

  int n_passes = (b_end + cluster_width - 1) / cluster_width;
  for (int b = 0; b < b_end; b += cluster_width) {
    std::fill_n(pointers, bucket_count, 0);
    for (auto x : v) pointers[(x >> b) & bitmask]++;
    int offset = 0;
    for (auto& pointer : pointers) pointer = std::exchange(offset, offset + pointer);

    for (auto x : v) bucket[pointers[(x >> b) & bitmask]++] = x;
    std::swap(bucket, v);
  }

  if ((n_passes & 1) == 1) std::memcpy(&v[0], &bucket[0], v.size_bytes());
}

void parallel_sort(std::span<uint32_t> v) {
  int n_threads = tbb::this_task_arena::max_concurrency();
  constexpr int cluster_width = 8;
  constexpr int bucket_count = 1 << cluster_width;
  constexpr uint32_t bitmask = (1 << cluster_width) - 1;
  auto n_thread_items = (v.size() + n_threads - 1) / n_threads;
  auto bucket_storage = std::vector<uint32_t>(v.size());
  auto bucket = std::span<uint32_t>(bucket_storage);
  auto counts = std::vector<uint32_t>(bucket_count * n_threads);
  auto offsets = std::vector<uint32_t>(bucket_count * n_threads);

  for (int b = 0; b < 32; b += cluster_width) {
    std::ranges::fill(counts, 0);
    std::ranges::fill(offsets, 0);

    tbb::parallel_for(0, n_threads, [&](int tid) {
      size_t start = n_thread_items * tid;
      size_t end = std::min(start + n_thread_items, v.size());
      auto ptr = &counts[tid * bucket_count];
      for (size_t i = start; i < end; i++) ptr[((v[i] >> b) & bitmask)]++;
    });

    uint32_t acc = 0;
    for (auto i = 0u; i < bucket_count; i++)
      for (auto tid = 0u; tid < n_threads; tid++) {
        auto p = tid * bucket_count + i;
        offsets[p] = acc;
        acc += counts[p];
      }

    tbb::parallel_for(0, n_threads, [&](int tid) {
      auto start = n_thread_items * tid;
      size_t end = std::min(start + n_thread_items, v.size());
      for (size_t i = start; i < end; i++) {
        auto ptr = &offsets[tid * bucket_count];
        bucket[ptr[((v[i] >> b) & bitmask)]++] = v[i];
      }
    });

    std::swap(bucket, v);
  }
}

void sort(std::span<int32_t> v) {
  for (auto& x : v) x ^= 1 << 31;
  parallel_sort(std::span<uint32_t>((uint32_t*)v.data(), v.size()));
  for (auto& x : v) x ^= 1 << 31;
}
void sort(std::span<float> v_) {
  auto v = std::span<uint32_t>((uint32_t*)&v_[0], v_.size());
  for (auto& x : v) {
    if (x >> 31)
      x = ~x;
    else
      x ^= 1 << 31;
  }
  parallel_sort(v);
  for (auto& x : v) {
    if (x >> 31)
      x ^= 1 << 31;
    else
      x = ~x;
  }
}