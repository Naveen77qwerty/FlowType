add_executable(domain_tests
    DomainModelsTest.cpp
)

target_link_libraries(domain_tests
    PRIVATE
        typing_domain
)

add_test(NAME domain_tests COMMAND domain_tests)

add_executable(scoring_rules_tests
    ScoringRulesTest.cpp
)

target_link_libraries(scoring_rules_tests
    PRIVATE
        typing_domain
)

add_test(NAME scoring_rules_tests COMMAND scoring_rules_tests)

add_executable(skill_model_tests
    SkillModelTest.cpp
)

target_link_libraries(skill_model_tests
    PRIVATE
        typing_domain
)

add_test(NAME skill_model_tests COMMAND skill_model_tests)
