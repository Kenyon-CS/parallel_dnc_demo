# Parallel Divide-and-Conquer Demo (C++17)

This repo demonstrates **divide-and-conquer parallelism** using a **parallel merge sort** implemented with `std::async` (fork–join).

## Build
```bash
make
```

## Run
Sequential:
```bash
./dnc_parallel_demo 5000000 seq
```

Parallel (reasonable cutoff):
```bash
./dnc_parallel_demo 5000000 par 50000
```

Parallel with too-small cutoff (often slower due to overhead):
```bash
./dnc_parallel_demo 5000000 par 2000
```

## Discussion prompts
- Why does the merge step limit speedup? (Amdahl)
- What happens if you remove the cutoff or depth limit?
- Why might performance stop scaling at 4–8 cores?
- Where could false sharing appear in similar code?
