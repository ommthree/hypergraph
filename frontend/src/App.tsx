import { useState } from 'react'
import './App.css'

function App() {
  const [count, setCount] = useState(0)

  return (
    <div className="app">
      <header className="app-header">
        <h1>Causal Hypergraph Simulator</h1>
        <p>Interactive modeling of multi-cause causal mechanisms</p>
      </header>

      <main className="app-main">
        <div className="placeholder">
          <h2>Phase 1: Backend Development</h2>
          <p>Frontend UI coming in Phase 2-3</p>
          <button onClick={() => setCount(count + 1)}>
            Test Button (clicked {count} times)
          </button>
        </div>
      </main>

      <footer className="app-footer">
        <p>Owen Matthews | PwC</p>
      </footer>
    </div>
  )
}

export default App
