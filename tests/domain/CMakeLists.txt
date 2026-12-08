add_executable(domain_tests
    DomainModelsTest.cpp
)

target_link_libraries(domain_tests
    PRIVATE
        typing_domain
)

add_test(NAME domain_tests COMMAND domain_tests)
