#include "gtest/utils_gtest.h"
#include "yaml-schema-cpp/internal/config.h"
#include "yaml-schema-cpp/yaml_schema.hpp"

std::string ROOT_DIR = _YAML_SCHEMA_CPP_ROOT_DIR;

using namespace yaml_schema_cpp;

TEST(schema, plain_yaml)
{
    std::stringstream log;
    auto              node_schema = loadSchema(
        "test1.schema", {ROOT_DIR + "/test/schema/folder_schema", ROOT_DIR + "/test/schema/other_folder_schema"}, log);
    EXPECT_TRUE(node_schema.IsDefined());
    std::cout << log.str() << std::endl;
}

TEST(schema, follow)
{
    std::stringstream log;
    auto              node_schema = loadSchema(
        "test2.schema", {ROOT_DIR + "/test/schema/folder_schema", ROOT_DIR + "/test/schema/other_folder_schema"}, log);
    EXPECT_TRUE(node_schema.IsDefined());
    std::cout << log.str() << std::endl;
}

TEST(schema, empty)
{
    std::stringstream log;
    auto              node_schema = loadSchema(
        "empty.schema", {ROOT_DIR + "/test/schema/folder_schema", ROOT_DIR + "/test/schema/other_folder_schema"}, log);

    EXPECT_TRUE(node_schema.IsDefined());
    std::cout << log.str() << std::endl;
}

TEST(schema, nontrivial_options_default_value)
{
    std::stringstream log;
    auto              node_schema =
        loadSchema("nontrivial_options_default_value.schema",
                   {ROOT_DIR + "/test/schema/folder_schema", ROOT_DIR + "/test/schema/other_folder_schema"},
                   log);
    EXPECT_TRUE(node_schema.IsDefined());
    std::cout << "node_schema: \n" << node_schema << std::endl;
    std::cout << log.str() << std::endl;
}

TEST(schema, wrong)
{
    std::list<std::string> wrong_schemas{"not_base",
                                         "not_doc",
                                         "not_mandatory",
                                         "not_type",
                                         "wrong_default_options",
                                         "wrong_default",
                                         "wrong_doc",
                                         "wrong_expression",
                                         "wrong_expression2",
                                         "wrong_mandatory",
                                         "wrong_options",
                                         "wrong_options2",
                                         "wrong_value_options",
                                         "wrong_value",
                                         "value_without_doc",
                                         "follow_cycle",
                                         "expression_unknown_param",
                                         "expression_chain",
                                         "expression_self",
                                         "expression_sequence_default",
                                         "expression_bad_syntax",
                                         "expression_default_mandatory",
                                         "expression_literal_min_greater",
                                         "wrong_scalar",
                                         "wrong_scalar_ignore_typo"};

    for (auto w_schema : wrong_schemas)
    {
        std::stringstream log;
        std::cout << "Checking " << w_schema << ".schema..." << std::endl;
        auto node_schema = loadSchema(w_schema + ".schema", {ROOT_DIR + "/test/wrong_schema"}, log);
        EXPECT_FALSE(node_schema.IsDefined());
        std::cout << log.str() << std::endl;
    }
}

TEST(schema, override)
{
    std::list<std::string> schemas{"same_param", "same_param_diff_type"};

    for (auto w_schema : schemas)
    {
        std::stringstream log;
        std::cout << "Checking " << w_schema << ".schema..." << std::endl;
        auto node_schema = loadSchema(w_schema + ".schema", {ROOT_DIR + "/test/schema"}, log);
        EXPECT_TRUE(node_schema.IsDefined());
        std::cout << log.str() << std::endl;
    }
}

TEST(schema, override_not_allowed)
{
    std::list<std::string> schemas{"same_param", "same_param_diff_type"};

    for (auto w_schema : schemas)
    {
        std::stringstream log;
        std::cout << "Checking " << w_schema << ".schema..." << std::endl;
        auto node_schema = loadSchema(w_schema + ".schema", {ROOT_DIR + "/test/schema"}, log, false);
        EXPECT_FALSE(node_schema.IsDefined());
    }
}

TEST(schema, validate_all_schemas)
{
    EXPECT_TRUE(validateAllSchemas({ROOT_DIR + "/test/schema/folder_schema",
                                    ROOT_DIR + "/test/schema/other_folder_schema",
#if _EIGEN_FOUND == 1
                                    ROOT_DIR + "/test/schema/complex_case",
#endif
                                    ROOT_DIR + "/test/schema/own_type",
                                    ROOT_DIR + "/test/schema/range",
                                    ROOT_DIR + "/test/schema/strict",
                                    ROOT_DIR + "/test/schema/type_derived"},
                                   true));
    EXPECT_FALSE(validateAllSchemas({ROOT_DIR + "/test/wrong_schema"}, true));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    // ::testing::GTEST_FLAG(filter) = "schema.wrong"; // Test only this one
    //::testing::GTEST_FLAG(filter) = "schema.*"; // Test only the tests in this group
    return RUN_ALL_TESTS();
}
