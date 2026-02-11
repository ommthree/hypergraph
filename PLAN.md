# Causal Hypergraph Simulator - Project Plan

## Executive Summary

A web-based toy model for simulating and visualizing causal hypergraphs, designed for catastrophe and climate risk modeling. The system allows users to define multi-cause mechanisms (hyperedges) that fire when preconditions are met, creating cascading effects through a network. Unlike traditional pairwise graphs, this hypergraph approach preserves higher-order interactions where multiple causes jointly drive outcomes.

**Core Technologies:** C++20 backend (simulation engine) + React/TypeScript frontend (visual editor & real-time visualization)

---

## 1. Vision & Motivation

### The Problem
Traditional risk models use logic trees with fixed branch weights, which struggle with:
- **Cascades**: Failures propagating through interdependent systems
- **Feedbacks**: Circular causation and reinforcing loops
- **Multi-cause mechanisms**: Joint effects (e.g., flood depth + velocity + duration → structural damage)
- **Non-stationary dynamics**: Time-evolving probabilities

### The Solution: Causal Hypergraphs
A **directed hypergraph** generalizes graphs: a hyperedge connects a *set* of source nodes (tail) to a *set* of target nodes (head), written as `e = (Tail(e), Head(e))`.

**Example:** `{depth, velocity, duration} ⇒ {scour, degradation}`

This makes multi-cause interactions first-class citizens, preserving system dynamics that get distorted when forced into pairwise links.

### Key Features
1. **Visual DSL Editor**: Drag-and-drop interface for building hypergraph models
2. **Real-time Simulation**: Step-by-step execution with animated propagation
3. **Provenance Tracking**: Causal event graph showing which events enabled which outcomes
4. **Extensible**: JSON-based model definitions for sharing/versioning

---

## 2. System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    React Frontend (Port 5173)               │
│  ┌──────────────┬──────────────────┬─────────────────────┐ │
│  │ Visual Editor│  Simulation View │  Analysis Dashboard │ │
│  │ (Build Mode) │  (Live Animation)│  (Event Graph)      │ │
│  └──────────────┴──────────────────┴─────────────────────┘ │
│         ↕ REST API & WebSocket (JSON)                       │
└─────────────────────────────────────────────────────────────┘
                              ↕
┌─────────────────────────────────────────────────────────────┐
│              C++ Backend Server (Port 8080)                 │
│  ┌──────────────┬──────────────────┬─────────────────────┐ │
│  │ HTTP Server  │  Simulation Core │  Expression Eval    │ │
│  │ (Crow)       │  (Hypergraph)    │  (Guards/Formulas)  │ │
│  └──────────────┴──────────────────┴─────────────────────┘ │
└─────────────────────────────────────────────────────────────┘
```

### Data Flow
1. **Model Definition** (JSON): User creates hypergraph via UI → POSTs to `/api/model`
2. **Simulation**: Backend executes step-by-step → streams state updates via WebSocket
3. **Visualization**: Frontend renders animated node values, edge firings, cascades
4. **Analysis**: User explores causal event graph, exports provenance traces

---

## 3. Data Model

### 3.1 Node (State Variable)
```json
{
  "name": "d",
  "type": "float",
  "initial": 0.5,
  "bounds": [0.0, 10.0],
  "units": "m",
  "description": "Flood depth"
}
```

**Types:**
- `float`: Continuous variables (depth, velocity, damage indices)
- `bool`: Binary states (substation failed, systemic loss triggered)
- `categorical`: Discrete labels (severity: low/med/high)

### 3.2 Hyperedge (Mechanism)
```json
{
  "name": "H1_hydrodynamic_loading",
  "tail": ["d", "v", "tau"],
  "head": ["s", "sigma"],
  "guard": {
    "type": "conjunction",
    "conditions": [
      {"var": "d", "op": ">", "threshold": 2.0},
      {"var": "v", "op": ">", "threshold": 1.2},
      {"var": "tau", "op": ">", "threshold": 4.0}
    ]
  },
  "update": {
    "type": "formula",
    "outputs": {
      "s": "0.3*d + 0.2*v + 0.1*tau + gauss(0, 0.05)",
      "sigma": "clamp(0.05*d + 0.1*v + 0.03*tau + gauss(0, 0.02), 0, 1)"
    }
  }
}
```

**Guard Types:**
- `conjunction`: All conditions must be true (AND)
- `disjunction`: Any condition must be true (OR)
- `expression`: Free-form boolean expression

**Update Types:**
- `formula`: Deterministic arithmetic expressions
- `bernoulli_logistic`: Probabilistic binary outcome (sigmoid function)
- `table`: Lookup-based (for categorical outputs)
- `custom`: User-provided function (future: scripting language)

### 3.3 Event (Firing Record)
```json
{
  "id": 42,
  "edge": "H1_hydrodynamic_loading",
  "time": 7,
  "consumed": ["d", "v", "tau"],
  "produced": ["s", "sigma"],
  "values": {"s": 1.23, "sigma": 0.45}
}
```

Used to construct causal event graph: event A → event B if B consumed a variable A produced.

---

## 4. JSON DSL Specification

### 4.1 Design Principles
1. **Human-readable**: Easy to hand-edit for power users
2. **Serializable**: Save/load models, version control
3. **Validatable**: JSON Schema for error checking
4. **Extensible**: Add new node types, update functions without code changes

### 4.2 Expression Language (Guards & Formulas)

**Supported Operations:**
- Arithmetic: `+`, `-`, `*`, `/`, `^` (power)
- Comparison: `>`, `<`, `>=`, `<=`, `==`, `!=`
- Logical: `and`, `or`, `not`
- Functions: `sqrt`, `exp`, `log`, `sigmoid`, `clamp`, `gauss` (stochastic)

**Examples:**
```javascript
// Guard: depth > 2.0 AND (velocity > 1.2 OR duration > 6.0)
"(d > 2.0) and ((v > 1.2) or (tau > 6.0))"

// Update formula: linear combination with noise
"0.3*d + 0.2*v + 0.1*tau + gauss(0, 0.05)"

// Probabilistic: logistic regression
"sigmoid(-3.0 + 1.4*s + 3.0*sigma)"
```

### 4.3 Model File Structure
```json
{
  "metadata": {
    "name": "Flood Cascade Example",
    "description": "Industrial estate flooding with infrastructure failure",
    "version": "1.0",
    "author": "Owen Matthews"
  },
  "nodes": [ /* array of node definitions */ ],
  "hyperedges": [ /* array of hyperedge definitions */ ],
  "exogenous": {
    "type": "sinusoidal",
    "variables": ["d", "v", "tau"],
    "parameters": { /* driver config */ }
  },
  "simulation": {
    "duration": 20,
    "seed": 42
  }
}
```

---

## 5. Implementation Phases

### Phase 1: Core C++ Engine (Week 1-2)
**Goal:** Functional CLI simulator that outputs JSON traces

**Tasks:**
- [x] Data structures: `Node`, `Hyperedge`, `Event`, `CausalHypergraph`
- [x] Expression evaluator: Parse and execute guards/formulas
- [x] Simulation engine: `step()` function with sequential firing policy
- [x] Event logging: Track consumed/produced variables for provenance
- [x] JSON I/O: `nlohmann/json` for model definition + state serialization
- [x] Example models: Flood cascade, supply chain, epidemic (hardcoded)
- [x] CLI: `./hypergraph_sim --model flood.json --output trace.json`

**Deliverables:**
- `backend/core/Node.h`, `Hyperedge.h`, `Event.h`
- `backend/core/CausalHypergraph.h/.cpp`
- `backend/core/ExpressionEvaluator.h/.cpp`
- `backend/main.cpp` (CLI entry point)
- `examples/flood.json` (example model)

**Dependencies:**
- `nlohmann/json` (JSON parsing)
- C++20 standard library (no external math libs initially)

---

### Phase 2: Basic Web Interface (Week 2-3)
**Goal:** View models in browser, trigger simulations via REST API

**Tasks:**
- [x] Crow HTTP server setup
- [x] REST endpoints:
  - `POST /api/model` (upload JSON model)
  - `GET /api/model` (retrieve current model)
  - `POST /api/simulate` (run simulation, return full trace)
  - `GET /api/state` (get current step state)
- [x] React scaffold (Vite + TypeScript)
- [x] Simple UI: JSON text area → submit → display state as table
- [x] Basic visualization: Node-link diagram (not hypergraph yet)

**Deliverables:**
- `backend/server/server.cpp` (Crow routes)
- `frontend/src/App.tsx` (main React component)
- `frontend/src/api/client.ts` (API wrapper)
- `frontend/src/components/StateView.tsx` (table display)
- `frontend/src/components/GraphView.tsx` (basic D3 layout)

**Dependencies:**
- Backend: Crow (header-only HTTP framework)
- Frontend: React 18, D3.js, Axios/Fetch API

---

### Phase 3: Visual DSL Editor (Week 3-5)
**Goal:** Drag-and-drop model builder, no JSON editing required

**Tasks:**
- [x] React Flow canvas integration
- [x] Node creation: Palette with float/bool/cat buttons
- [x] Hyperedge creation: Multi-select tail → multi-select head
- [x] Property panels:
  - Node editor: name, type, bounds, initial value
  - Hyperedge editor: guard builder (visual + text modes)
  - Formula editor: Monaco or CodeMirror with syntax highlighting
- [x] Guard builder UI:
  - Dropdown for variable selection
  - Dropdown for operator (`>`, `<`, `AND`, `OR`)
  - Input for threshold values
  - Toggle between visual blocks and raw text
- [x] Update builder UI:
  - Template picker: "Linear Combination", "Logistic", "Custom"
  - Parameter sliders for coefficients
  - Preview of generated formula
- [x] Save/load model files (download JSON, upload from disk)
- [x] Validation: Real-time schema checking, highlight errors

**Deliverables:**
- `frontend/src/components/editor/HypergraphCanvas.tsx`
- `frontend/src/components/editor/NodePalette.tsx`
- `frontend/src/components/editor/PropertyPanel.tsx`
- `frontend/src/components/editor/GuardBuilder.tsx`
- `frontend/src/components/editor/FormulaBuilder.tsx`
- `frontend/src/lib/modelValidator.ts`

**Dependencies:**
- React Flow (or Cytoscape.js)
- Monaco Editor (for formula editing)

---

### Phase 4: Live Simulation Visualization (Week 5-7)
**Goal:** Animated, real-time view of hypergraph dynamics

**Tasks:**
- [x] WebSocket streaming: Backend pushes state updates each step
- [x] Bipartite incidence layout: Nodes top, hyperedges bottom
- [x] Animation system:
  - Node color intensity reflects value (heatmap for floats)
  - Nodes pulse when updated
  - Edges glow amber when enabled, green when fired
  - Particle effects: flow from tail → edge → head
- [x] Timeline component:
  - Raster view (rows = edges, cols = time, green = fired)
  - Scrubber bar for playback control
- [x] Simulation controls:
  - Play/Pause/Step buttons
  - Speed slider (100ms to 2s per step)
  - Reset button
- [x] State inspector: Hover over node → tooltip with value history

**Deliverables:**
- `backend/server/websocket.cpp` (WebSocket++ integration)
- `frontend/src/components/simulation/IncidenceView.tsx`
- `frontend/src/components/simulation/TimelineRaster.tsx`
- `frontend/src/components/simulation/SimulationControls.tsx`
- `frontend/src/lib/animations.ts` (Framer Motion configs)

**Dependencies:**
- Backend: WebSocket++ (or Crow's WebSocket support)
- Frontend: Framer Motion, D3.js force simulation

---

### Phase 5: Causal Analysis & Polish (Week 7-8)
**Goal:** Provenance exploration, export, UX refinements

**Tasks:**
- [x] Causal event graph view:
  - Nodes = events, edges = dependency arrows
  - Layered layout (time on X-axis)
  - Click event → highlight causal ancestors/descendants
- [x] Path tracing:
  - Click outcome node → highlight all causal paths leading to it
  - Color-code by contribution (if probabilistic)
- [x] Export features:
  - PNG/SVG (current visualization)
  - JSON (model + trace)
  - PDF report (multi-page: model summary, timeline, event graph)
- [x] Model library:
  - Preset examples (flood, supply chain, epidemic)
  - User can save custom models to library
- [x] UX polish:
  - Dark mode toggle
  - Keyboard shortcuts (spacebar = pause, arrow keys = step)
  - Responsive layout (works on tablets)
  - Error handling with user-friendly messages

**Deliverables:**
- `frontend/src/components/analysis/EventGraph.tsx`
- `frontend/src/components/analysis/PathTracer.tsx`
- `frontend/src/lib/export.ts` (PNG, PDF generation)
- `frontend/src/lib/modelLibrary.ts` (preset management)
- `frontend/src/styles/` (Tailwind config, dark mode)

**Dependencies:**
- html2canvas or dom-to-image (for PNG export)
- jsPDF (for PDF generation)

---

## 6. Technical Specifications

### 6.1 Backend (C++)

**Structure:**
```
backend/
├── core/               # Core simulation engine
│   ├── Node.h/cpp
│   ├── Hyperedge.h/cpp
│   ├── Event.h/cpp
│   ├── CausalHypergraph.h/cpp
│   └── ExpressionEvaluator.h/cpp
├── server/             # HTTP/WebSocket server
│   ├── server.cpp
│   ├── routes.h/cpp
│   └── websocket.h/cpp
├── utils/              # Utilities
│   └── json_io.h/cpp
└── main.cpp            # Entry point
```

**Key Classes:**

```cpp
// Node: State variable
class Node {
public:
    std::string name;
    NodeType type;  // FLOAT, BOOL, CATEGORICAL
    double value;   // Current value (doubles for all, cast for bool)
    double min, max;  // Bounds (for validation)
    std::string units;
    std::string description;
};

// Hyperedge: Causal mechanism
class Hyperedge {
public:
    std::string name;
    std::vector<std::string> tail;  // Source nodes
    std::vector<std::string> head;  // Target nodes
    Guard guard;  // Enablement condition
    Update update;  // Function to compute head values

    bool is_enabled(const State& state) const;
    State fire(const State& state, RNG& rng) const;
};

// Event: Firing record
struct Event {
    int id;
    std::string edge_name;
    int time;
    std::vector<std::string> consumed;
    std::vector<std::string> produced;
    State values;  // Head variable values after firing
};

// CausalHypergraph: Main simulation class
class CausalHypergraph {
public:
    void add_node(const Node& node);
    void add_hyperedge(const Hyperedge& edge);

    // Simulation
    void reset();
    SimulationStep step();  // Returns (enabled_edges, fired_edges)
    const std::vector<Event>& get_event_log() const;

    // I/O
    void load_from_json(const std::string& json_str);
    std::string to_json() const;

private:
    std::unordered_map<std::string, Node> nodes_;
    std::vector<Hyperedge> hyperedges_;
    std::vector<Event> event_log_;
    State current_state_;
    int time_;
};
```

**Expression Evaluator:**
```cpp
class ExpressionEvaluator {
public:
    // Parse expression string into AST
    static Expr parse(const std::string& expr_str);

    // Evaluate with variable bindings
    static double eval(const Expr& expr, const State& state, RNG& rng);

    // For guards (returns bool)
    static bool eval_bool(const Expr& expr, const State& state);
};
```

### 6.2 Frontend (React + TypeScript)

**Structure:**
```
frontend/
├── src/
│   ├── components/
│   │   ├── editor/          # DSL editor components
│   │   ├── simulation/      # Live simulation view
│   │   ├── analysis/        # Event graph, path tracing
│   │   └── ui/              # Reusable UI (buttons, panels)
│   ├── lib/
│   │   ├── api.ts           # Backend API client
│   │   ├── modelValidator.ts
│   │   ├── animations.ts
│   │   └── export.ts
│   ├── hooks/               # Custom React hooks
│   ├── store/               # Zustand state management
│   ├── types/               # TypeScript interfaces
│   └── App.tsx
├── public/
│   └── examples/            # Preset model JSON files
├── package.json
├── vite.config.ts
└── tsconfig.json
```

**Key Types:**
```typescript
// Model definition
interface Model {
  metadata: {
    name: string;
    description: string;
    version: string;
    author: string;
  };
  nodes: Node[];
  hyperedges: Hyperedge[];
  exogenous?: ExogenousDriver;
  simulation: {
    duration: number;
    seed: number;
  };
}

interface Node {
  name: string;
  type: 'float' | 'bool' | 'categorical';
  initial: number | boolean | string;
  bounds?: [number, number];
  units?: string;
  description?: string;
}

interface Hyperedge {
  name: string;
  tail: string[];
  head: string[];
  guard: Guard;
  update: Update;
}

// Simulation state
interface SimulationState {
  time: number;
  nodeValues: Record<string, number | boolean | string>;
  enabledEdges: string[];
  firedEdges: string[];
  events: Event[];
}
```

**State Management (Zustand):**
```typescript
interface HypergraphStore {
  // Model editing
  model: Model | null;
  setModel: (model: Model) => void;
  addNode: (node: Node) => void;
  addHyperedge: (edge: Hyperedge) => void;

  // Simulation
  simulationState: SimulationState | null;
  isPlaying: boolean;
  playbackSpeed: number;
  play: () => void;
  pause: () => void;
  step: () => void;
  reset: () => void;

  // Selection
  selectedNode: string | null;
  selectedEdge: string | null;
  setSelection: (type: 'node' | 'edge', id: string) => void;
}
```

---

## 7. Example: Flood Cascade Model

### Narrative
An industrial estate experiences flooding. Joint hydrodynamic forces (depth + velocity + duration) cause structural damage (scour + degradation). If damage is severe, the electrical substation fails. If the substation fails *and* damage is high, the entire facility suffers systemic loss.

### Nodes
- **Hydrodynamics** (exogenous): `d` (depth, m), `v` (velocity, m/s), `τ` (duration, h)
- **Damage**: `s` (scour proxy), `σ` (degradation ∈ [0,1])
- **Infrastructure**: `P_fail` (substation failed, bool)
- **Outcome**: `Λ` (systemic loss, bool)

### Hyperedges
1. **H1 (Hydrodynamic Loading):**
   - Tail: `{d, v, τ}`
   - Head: `{s, σ}`
   - Guard: `d > 2.0 AND v > 1.2 AND τ > 4.0`
   - Update:
     ```
     s = 0.3*d + 0.2*v + 0.1*τ + gauss(0, 0.05)
     σ = clamp(0.05*d + 0.1*v + 0.03*τ + gauss(0, 0.02), 0, 1)
     ```

2. **H3 (Substation Failure):**
   - Tail: `{s, σ}`
   - Head: `{P_fail}`
   - Guard: `s > 0.8 OR σ > 0.4`
   - Update: `P_fail = bernoulli(sigmoid(-3.0 + 1.4*s + 3.0*σ))`

3. **H2 (Systemic Loss):**
   - Tail: `{s, σ, P_fail}`
   - Head: `{Λ}`
   - Guard: `P_fail AND (s > 1.0 OR σ > 0.5)`
   - Update: `Λ = bernoulli(sigmoid(-2.0 + 0.9*s + 1.4*σ + 1.0))`

### Causal Path Example
```
t=0: Exogenous drivers start (d=0.5, v=0.4, τ=0.5)
t=7: Flood intensifies (d=3.2, v=1.8, τ=5.2) → H1 enabled & fires
     → produces s=1.45, σ=0.62
t=8: H3 enabled (σ > 0.4) → fires with p=0.73 → P_fail=True
t=9: H2 enabled (P_fail AND σ>0.5) → fires with p=0.84 → Λ=True
```

**Event graph:** `E_H1(t=7) → E_H3(t=8) → E_H2(t=9)`

---

## 8. Success Criteria

### Phase 1 (Engine)
- [x] CLI can load `flood.json` and output valid trace
- [x] Event log correctly tracks consumed/produced variables
- [x] Expression evaluator handles all example formulas without crashes

### Phase 2 (Basic Web)
- [x] Can POST model JSON and GET simulation results via API
- [x] React UI displays node values in a table
- [x] Basic graph layout shows nodes and edges (not hypergraph yet)

### Phase 3 (Editor)
- [x] User can build flood model from scratch without editing JSON
- [x] Guard builder supports AND/OR with 3+ conditions
- [x] Formula editor has autocomplete for variable names
- [x] Saved model JSON matches hand-written examples

### Phase 4 (Animation)
- [x] Nodes visually pulse when updated
- [x] Edges change color (grey → amber → green) during firing
- [x] Timeline raster updates in real-time
- [x] Can pause/step through simulation at any time

### Phase 5 (Analysis)
- [x] Event graph correctly shows causal dependencies
- [x] Clicking outcome node highlights all ancestor events
- [x] Can export PDF report with all views
- [x] Dark mode works without visual bugs

---

## 9. Future Extensions (Post-MVP)

### 9.1 Parallel Firing Policy
Currently sequential (process enabled edges one at a time). Add:
- **Non-conflicting parallel:** Fire all enabled edges whose heads don't overlap
- **Conflict resolution:** User-defined priority rules

### 9.2 Bayesian Learning
Attach priors to hyperedge parameters (e.g., logistic coefficients). After observing events:
- Update posteriors via Bayes rule
- Propagate uncertainty to outcome probabilities
- Display credible intervals on parameters

### 9.3 Continuous Time
Replace discrete steps with intensity functions λ_e(t):
- Simulate event times via Poisson thinning (Ogata algorithm)
- Compose event-time distributions across causal paths

### 9.4 Advanced Visualizations
- **3D hypergraph:** Wolfram-style multiway evolution diagram
- **Sankey diagram:** Flow of probability mass through paths
- **Heatmap:** Node activation frequency over time

### 9.5 Scripting Language
Embed Lua or JavaScript for custom update functions (beyond DSL formulas).

### 9.6 Collaborative Editing
Multiple users edit same model (WebSocket sync, CRDT for conflict resolution).

---

## 10. Development Environment Setup

### Prerequisites
- **C++ Compiler:** GCC 11+ or Clang 14+ (C++20 support)
- **CMake:** 3.20+
- **Node.js:** 18+
- **Git:** 2.30+

### Backend Build
```bash
cd backend
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./hypergraph_sim --model ../../examples/flood.json
```

### Frontend Development
```bash
cd frontend
npm install
npm run dev  # Vite dev server on localhost:5173
```

### Full Stack
```bash
# Terminal 1: Start backend
cd backend/build
./hypergraph_server --port 8080

# Terminal 2: Start frontend
cd frontend
npm run dev
```

Open `http://localhost:5173` in browser.

---

## 11. Testing Strategy

### Unit Tests (C++)
- Expression evaluator: Parse & eval correctness
- Guard logic: Boolean combinations
- Update formulas: Deterministic and stochastic outputs
- Event logging: Provenance tracking

Use Google Test or Catch2.

### Integration Tests (Full Stack)
- Upload model via API → verify state updates
- WebSocket streaming → check message ordering
- Model validation → ensure invalid JSON rejected

### Visual Regression Tests
- Capture screenshots of key UI states
- Compare against baselines (Percy or Chromatic)

### Property-Based Tests
- Fuzz expression parser with random strings
- Verify simulation is deterministic given fixed seed

---

## 12. Deployment (Optional)

### Docker Setup
```dockerfile
# backend/Dockerfile
FROM gcc:13 AS builder
COPY . /app
WORKDIR /app/build
RUN cmake .. && make -j4

FROM debian:bookworm-slim
COPY --from=builder /app/build/hypergraph_server /usr/local/bin/
EXPOSE 8080
CMD ["hypergraph_server", "--port", "8080"]
```

### Docker Compose
```yaml
version: '3.8'
services:
  backend:
    build: ./backend
    ports:
      - "8080:8080"

  frontend:
    build: ./frontend
    ports:
      - "80:80"
    depends_on:
      - backend
```

### Cloud Deployment
- **Backend:** AWS ECS, GCP Cloud Run, or fly.io
- **Frontend:** Vercel, Netlify, or Cloudflare Pages
- **Database:** (Future) PostgreSQL for storing user models

---

## 13. Documentation Roadmap

1. **README.md:** Quick start, screenshots
2. **API.md:** REST endpoints, WebSocket protocol
3. **DSL_REFERENCE.md:** Complete grammar for guards/formulas
4. **EXAMPLES.md:** Annotated model files (flood, supply chain, epidemic)
5. **ARCHITECTURE.md:** Deep dive into engine internals
6. **CONTRIBUTING.md:** Guidelines for contributors

---

## 14. Risk & Mitigation

| Risk | Impact | Mitigation |
|------|--------|------------|
| Expression evaluator too limited | Users can't express complex logic | Start simple, extend iteratively; fallback to scripting language |
| Performance bottleneck (large models) | UI lags during simulation | Profile & optimize hot paths; Web Workers for computation |
| Complex hypergraphs hard to visualize | Users confused by layout | Implement multiple layout algorithms (force, hierarchical, manual) |
| WebSocket drops during long sims | Lost state updates | Add reconnection logic; backend buffers recent history |

---

## 15. Timeline Summary

| Phase | Duration | Key Milestone |
|-------|----------|---------------|
| Phase 1 | 1-2 weeks | CLI simulator outputs valid JSON traces |
| Phase 2 | 1 week | Web UI displays simulation via REST API |
| Phase 3 | 2 weeks | Visual editor creates models without JSON |
| Phase 4 | 2 weeks | Real-time animated simulation view |
| Phase 5 | 1 week | Causal analysis + export + polish |
| **Total** | **7-8 weeks** | MVP ready for user testing |

---

## 16. Success Metrics (Post-Launch)

- **Usability:** Non-technical users can build a 3-edge model in <10 minutes
- **Performance:** Simulations with 20 nodes, 10 edges run at >10 steps/sec
- **Adoption:** 3+ example models shared by community within 1 month
- **Extensibility:** New node type or update function added in <1 day

---

## 17. References

1. **Causal Hypergraphs & Risk Modeling:**
   - Velasco-Reyes & Pui (2026), "Rethinking Uncertainty: Why Disaster and Climate Risk Models Must Move Beyond Logic Trees" (SSRN)
   - Wolfram Physics Project: Causal graphs in hypergraph rewriting

2. **Hypergraph Theory:**
   - Wikipedia: Hypergraph, Directed Hypergraph
   - XGI Documentation (xgi-org.github.io)
   - HyperNetX (PNNL)

3. **Similar Tools:**
   - Wolfram Hypergraph Rewriting System (Wolfram Language)
   - SetReplace (Wolfram community project)
   - Graphery (educational graph visualizations)

---

## 18. Contact & Contribution

**Project Lead:** Owen Matthews (PwC)
**Repository:** https://github.com/omatthews/hypergraph (to be created)
**License:** MIT (pending)

**How to Contribute:**
1. Check `CONTRIBUTING.md` for guidelines
2. Pick an issue tagged `good-first-issue`
3. Submit PR with tests + docs
4. Join discussions in GitHub Discussions

---

## Appendix A: JSON Schema (Excerpt)

```json
{
  "$schema": "http://json-schema.org/draft-07/schema#",
  "type": "object",
  "required": ["metadata", "nodes", "hyperedges"],
  "properties": {
    "metadata": {
      "type": "object",
      "required": ["name", "version"],
      "properties": {
        "name": {"type": "string"},
        "description": {"type": "string"},
        "version": {"type": "string"},
        "author": {"type": "string"}
      }
    },
    "nodes": {
      "type": "array",
      "items": {
        "type": "object",
        "required": ["name", "type", "initial"],
        "properties": {
          "name": {"type": "string"},
          "type": {"enum": ["float", "bool", "categorical"]},
          "initial": {"type": ["number", "boolean", "string"]},
          "bounds": {
            "type": "array",
            "items": {"type": "number"},
            "minItems": 2,
            "maxItems": 2
          },
          "units": {"type": "string"},
          "description": {"type": "string"}
        }
      }
    },
    "hyperedges": {
      "type": "array",
      "items": {
        "type": "object",
        "required": ["name", "tail", "head", "guard", "update"],
        "properties": {
          "name": {"type": "string"},
          "tail": {
            "type": "array",
            "items": {"type": "string"},
            "minItems": 1
          },
          "head": {
            "type": "array",
            "items": {"type": "string"},
            "minItems": 1
          },
          "guard": {
            "type": "object",
            "required": ["type"],
            "properties": {
              "type": {"enum": ["conjunction", "disjunction", "expression"]},
              "conditions": {"type": "array"},
              "expression": {"type": "string"}
            }
          },
          "update": {
            "type": "object",
            "required": ["type"],
            "properties": {
              "type": {"enum": ["formula", "bernoulli_logistic", "table", "custom"]},
              "outputs": {"type": "object"},
              "formula": {"type": "string"}
            }
          }
        }
      }
    }
  }
}
```

---

*End of Plan Document*
