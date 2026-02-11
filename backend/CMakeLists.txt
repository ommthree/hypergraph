# Backend library
add_library(hypergraph_core
    src/core/Node.cpp
    src/core/Hyperedge.cpp
    src/core/Event.cpp
    src/core/CausalHypergraph.cpp
    src/core/ExpressionEvaluator.cpp
)

target_include_directories(hypergraph_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(hypergraph_core
    PUBLIC
        Threads::Threads
)

# Link nlohmann_json if available
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(hypergraph_core PUBLIC nlohmann_json::nlohmann_json)
endif()

# CLI executable
add_executable(hypergraph_sim
    src/main.cpp
)

target_link_libraries(hypergraph_sim
    PRIVATE
        hypergraph_core
)

# Server executable (if Crow is available)
if(TARGET crow)
    add_executable(hypergraph_server
        src/server/server.cpp
        src/server/routes.cpp
    )

    target_link_libraries(hypergraph_server
        PRIVATE
            hypergraph_core
            crow
    )

    # ASIO is required for Crow
    if(EXISTS "${CMAKE_SOURCE_DIR}/external/asio/asio/include")
        target_include_directories(hypergraph_server PRIVATE ${CMAKE_SOURCE_DIR}/external/asio/asio/include)
        target_compile_definitions(hypergraph_server PRIVATE ASIO_STANDALONE)
    endif()
endif()
