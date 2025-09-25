# Operating Systems Project – Document Indexing and Search System

👨‍💻 Authors

* Miguel Rocha Diegues - A107361 - migueldiegues24
* Francisco Jorge Salgado de Castro - A104433 - franciscocastro7

## 📁 Description

This project implements a client-server system in C that supports:
- Indexing documents with metadata (`-a`)
- Consulting a document by ID (`-c`)
- Deleting documents (`-d`)
- Counting lines containing a keyword (`-l`)
- Concurrent keyword search using `fork` + `exec` (`-s`)
- Remotely shutting down the server (`-f`)

The system uses:
- **Named pipes (FIFOs)** for communication
- **Concurrent processes** for parallel search
- **In-memory cache** with FIFO replacement policy
- **Persistence to disk** (`meta_index.dat`)
- Only **low-level system calls** (`open`, `read`, `write`, `dup2`, etc.)

---

## 🚀 Compilation

To compile the entire project:

```bash
make clean && make

▶️ Execution

1. Start the server
./bin/dserver <dataset> <cache_size>

2. Use the client
./bin/dclient -a "Title" "Author" 2024 ../dataset/1112.txt
./bin/dclient -c 1
./bin/dclient -l 1 keyword
./bin/dclient -s keyword 4
./bin/dclient -d 1
./bin/dclient -f


🧪 Automated Tests

In the tests/ folder you will find test scripts to evaluate:

-Performance of -s with different levels of parallelism:
bash scripts/test_s_parallel.sh

-Cache size impact:
bash scripts/test_cache_sizes.sh


🧠 Project Structure

SO/
├── bin/              # Compiled binaries
├── include/          # Header files (.h)
├── obj/              # Object files
├── tests/            # Test scripts
├── src/              # Source code (.c)
├── tmp/fifos/        # Named FIFOs
├── meta_index.dat    # Metadata persistence file
├── Makefile
└── relatorio.pdf     # Final report


