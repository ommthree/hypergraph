# Causal Hypergraph Simulator

A web-based toy model for simulating and visualizing causal hypergraphs for catastrophe and climate risk modeling.

![Status](https://img.shields.io/badge/status-in%20development-yellow)
![License](https://img.shields.io/badge/license-MIT-blue)

## Overview

This tool enables interactive modeling of multi-cause causal mechanisms using directed hypergraphs. Unlike traditional pairwise graphs, hyperedges connect sets of source nodes to sets of target nodes, preserving higher-order interactions critical for cascading failures, feedbacks, and non-stationary risk dynamics.

**Key Features:**
- 🎨 Visual DSL editor for drag-and-drop model building
- ⚡ Real-time simulation with animated propagation
- 🔍 Causal event graph for provenance tracking
- 📊 JSON-based model definitions for versioning/sharing

## Architecture

- **Backend:** C++20 simulation engine with Crow HTTP/WebSocket server
- **Frontend:** React 18 + TypeScript with D3.js visualization

## Quick Start

### Prerequisites
- C++ compiler (GCC 11+ or Clang 14+)
- CMake 3.20+
- Node.js 18+
- Git

### Build Backend
```bash
cd backend
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Run Frontend
```bash
cd frontend
npm install
npm run dev
```

### Run Full Stack
```bash
# Terminal 1: Backend server
cd backend/build
./hypergraph_server --port 8080

# Terminal 2: Frontend dev server
cd frontend
npm run dev
```

Open http://localhost:5173 in your browser.

## Project Status

Currently in **Phase 1** development (see [PLAN.md](PLAN.md) for details):
- [x] Project structure
- [ ] Core C++ engine
- [ ] Expression evaluator
- [ ] JSON I/O
- [ ] CLI interface

## Documentation

- [PLAN.md](PLAN.md) - Detailed implementation plan
- [examples/](examples/) - Example model files

## Example: Flood Cascade

```json
{
  "nodes": [
    {"name": "depth", "type": "float", "initial": 0.5, "units": "m"},
    {"name": "damage", "type": "float", "initial": 0.0},
    {"name": "failure", "type": "bool", "initial": false}
  ],
  "hyperedges": [
    {
      "name": "structural_damage",
      "tail": ["depth", "velocity", "duration"],
      "head": ["damage"],
      "guard": {"type": "expression", "expression": "depth > 2.0 and velocity > 1.2"},
      "update": {"type": "formula", "outputs": {"damage": "0.3*depth + 0.2*velocity"}}
    }
  ]
}
```

## License

MIT (pending)

## Contact

Owen Matthews - PwC Director
