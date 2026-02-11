#include "Event.h"

namespace hypergraph {

Event::Event(int id, const std::string& edge_name, int time)
    : id(id), edge_name(edge_name), time(time) {
}

} // namespace hypergraph
