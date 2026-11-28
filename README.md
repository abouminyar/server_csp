# Server Farm Workload Allocation — CSP (Assignment 4, Option B)

CS456: Artificial Intelligence

This program places virtual machines (VMs) on server racks without breaking any rule. It treats the job as a
**Constraint Satisfaction Problem (CSP)** and solves it with **recursive backtracking**, then compares plain
backtracking (the baseline) with backtracking that uses **MRV + Forward Checking**.
It uses no CSP library. Everything is written from scratch in one C++ file.

## The problem

- **Variables:** VM1, VM2, VM3, VM4
- **Domain:** RackA, RackB, RackC
- **Constraints:**
  - C1 Anti-Affinity (binary): `VM1 != VM2`
  - C2 Capacity (binary): VM3 and VM4 are not **both** on RackC
  - C3 Network Isolation (unary): VM4 is on RackA or RackB only

## Files

```
server_csp/
├── server_csp.cpp        # the full program (one file)
├── README.md
├── results.csv           # sample output (rewritten on every run)
└── inputs/
    ├── S1_base.txt            # the original problem
    ├── S2_no_isolation.txt    # C3 removed
    ├── S3_vm4_only_A.txt      # C3 made stricter: VM4 only on RackA
    ├── S4_vm1_away_vm4.txt    # S3 + new rule: VM1 and VM4 on different racks
    └── S5_gpu_on_C.txt        # VM3 and VM4 both need RackC, but C2 forbids it -> no solution
```

## Classes

| Class | Job |
|---|---|
| `Domain` | The racks still allowed for one VM |
| `Variable` | One VM: its name, its rack, and its domain |
| `Constraint` | **Abstract parent** of all constraints (`involves`, `isSatisfied`) |
| `DifferentConstraint` | Inherits `Constraint`: X and Y on different racks (C1) |
| `NotBothConstraint` | Inherits `Constraint`: X and Y not both on one rack (C2) |
| `OnlyConstraint` | Inherits `Constraint`: X only on certain racks (C3) |
| `CSP` | The whole problem: variables, domains, and constraints |
| `Results` | The counters used for the comparison |
| `Solver` | **Abstract parent**. Holds the recursive backtracking code |
| `NaiveSolver` | Inherits `Solver`: picks the next VM in order and does no pruning (baseline) |
| `SmartSolver` | Inherits `Solver`: uses MRV + Forward Checking |
| `Printer` | Prints the results table |

## How to build and run (Windows)

You need a C++ compiler that has `g++` (for example MinGW-w64). Check that it is installed:

```
g++ --version
```

Open a terminal **inside the `server_csp` folder** (the folder that holds `server_csp.cpp` and `inputs`).
You can use either CMD or PowerShell. The VS Code terminal is PowerShell by default.

### Step 1: Build (the same in CMD and PowerShell)

```
g++ -O2 -o server_csp.exe server_csp.cpp
```

Build again every time you change `server_csp.cpp`.

### Step 2: Run

**CMD** (the prompt looks like `C:\...\server_csp>`)

```bat
:: one problem
server_csp.exe inputs\S1_base.txt

:: all five problems
server_csp.exe inputs\S1_base.txt inputs\S2_no_isolation.txt inputs\S3_vm4_only_A.txt inputs\S4_vm1_away_vm4.txt inputs\S5_gpu_on_C.txt
```

**PowerShell** (the prompt starts with `PS`)

PowerShell needs `.\` before the program name. Without it you get the error
`'server_csp.exe' is not recognized ...`.

```powershell
# one problem
.\server_csp.exe inputs\S1_base.txt

# all five problems
.\server_csp.exe inputs\S1_base.txt inputs\S2_no_isolation.txt inputs\S3_vm4_only_A.txt inputs\S4_vm1_away_vm4.txt inputs\S5_gpu_on_C.txt

# or, shorter: every .txt file in the inputs folder
.\server_csp.exe (Get-ChildItem inputs\*.txt).FullName
```

### What you should see

The program runs two algorithms on each input file:

- `NAIVE`: plain backtracking (the baseline). It takes the VMs in file order and checks a value only when it is assigned.
- `MRV_FC`: backtracking with **MRV** (start with the VM that has the fewest racks left) and **Forward Checking** (after each assignment, remove impossible racks from the related VMs).

It prints one row per algorithm, then the solution it found, and saves the same numbers in `results.csv`:

```
scenario                algorithm  found  nodes   backtracks  time(sec)
-------------------------------------------------------------------------
S4_vm1_away_vm4.txt     NAIVE      yes    13      9           ...
  solution: VM1=RackB  VM2=RackA  VM3=RackA  VM4=RackA
S4_vm1_away_vm4.txt     MRV_FC     yes    4       0           ...
  solution: VM1=RackB  VM2=RackA  VM3=RackA  VM4=RackA
```

The `nodes` and `backtracks` columns are always the same. The `time` column changes from one machine to another.

## Input file format

Put one command on each line. A line that starts with `#` is a comment.

```
RACKS 3 RackA RackB RackC     # number of racks, then their names
VMS 4 VM1 VM2 VM3 VM4         # number of VMs, then their names
DIFFERENT VM1 VM2             # C1 Anti-Affinity
NOT_BOTH VM3 VM4 RackC        # C2 Capacity
ONLY VM4 2 RackA RackB        # C3 Network Isolation: VM, number of racks, rack names
END
```

To try a new scenario, write a new text file. You don't need to change the code.

### Output columns

- `found`: whether a solution was found.
- `nodes`: how many times a VM was given a rack that broke no constraint.
- `backtracks`: how many times a VM ran out of racks and the search went back up one level.
- `time(sec)`: the average time for one solve. Each solve is repeated for about half a second and the total time is divided by the number of runs.

Each row is followed by the solution that was found, or `solution: none`.
