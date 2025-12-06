# TODO: Add sources.
target_sources(parser-generator PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Translator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/GrammarFileVisitor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/LL1TableBuilder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/CodeGenerator.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Utils.cpp"
)
