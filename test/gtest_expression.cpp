

#include "gtest/utils_gtest.h"
#include "yaml-schema-cpp/internal/config.h"
#include "yaml-schema-cpp/yaml_schema.hpp"
#include "yaml-schema-cpp/yaml_server.hpp"
#include "yaml-schema-cpp/expression.hpp"

std::string ROOT_DIR   = _YAML_SCHEMA_CPP_ROOT_DIR;
std::string SCHEMA_DIR = ROOT_DIR + "/test/schema";

using namespace yaml_schema_cpp;

TEST(TestExpression, isExpression)
{
    ASSERT_FALSE(isExpression("enabled"));
    ASSERT_TRUE(isExpression("$ It only checks if first char is '$' !·$%&/()^\n:-*+-"));
}

TEST(TestExpression, evalExpressionBool)
{
    YAML::Node node_input;
    node_input["enabled"]      = true;
    node_input["disabled"]     = false;
    node_input["mode"]         = "auto";
    node_input["param_int"]    = 3;
    node_input["param_double"] = 3.1;

    ASSERT_TRUE(evalExpressionBool("$enabled", node_input));
    ASSERT_FALSE(evalExpressionBool("$disabled", node_input));

    ASSERT_TRUE(evalExpressionBool("$not( disabled )", node_input));
    ASSERT_FALSE(evalExpressionBool("$ not(enabled)", node_input));

    ASSERT_TRUE(evalExpressionBool("$disabled or  not(disabled)", node_input));
    ASSERT_FALSE(evalExpressionBool("$enabled  and (not(enabled))", node_input));

    ASSERT_FALSE(evalExpressionBool("$param_int  < 3", node_input));
    ASSERT_TRUE(evalExpressionBool("$param_int <= 3", node_input));
    ASSERT_TRUE(evalExpressionBool("$param_int>= 3", node_input));
    ASSERT_FALSE(evalExpressionBool("$param_int >   3", node_input));

    ASSERT_FALSE(evalExpressionBool("$param_double  < 3", node_input));
    ASSERT_FALSE(evalExpressionBool("$param_double <= 3", node_input));
    ASSERT_TRUE(evalExpressionBool("$param_double>= 3", node_input));
    ASSERT_TRUE(evalExpressionBool("$param_double >   3", node_input));

    ASSERT_FALSE(evalExpressionBool("$enabled and param_int <3", node_input));
    ASSERT_TRUE(evalExpressionBool("$enabled and param_int <=  3", node_input));
    ASSERT_TRUE(evalExpressionBool("$enabled and param_int  >= 3", node_input));
    ASSERT_FALSE(evalExpressionBool("$enabled and param_int>3", node_input));

    ASSERT_TRUE(evalExpressionBool("$mode == 'auto'", node_input));
    ASSERT_FALSE(evalExpressionBool("$not(mode == 'auto')", node_input));
    ASSERT_FALSE(evalExpressionBool("$mode <> 'auto'", node_input));
    ASSERT_FALSE(evalExpressionBool("$mode == 'manual'", node_input));
    ASSERT_TRUE(evalExpressionBool("$mode <> 'manual'", node_input));

    ASSERT_THROW(evalExpressionBool("$param2 > 3", node_input), std::runtime_error);
    ASSERT_THROW(evalExpressionBool("$param2 > 'manual'", node_input), std::runtime_error);
}

TEST(TestExpression, isExpreYaml)
{
    YAML::Node node_schema = YAML::LoadFile(ROOT_DIR + "/test/schema/folder_schema/expression.schema");

    ASSERT_FALSE(isExpression(node_schema["enabled"][MANDATORY]));
    ASSERT_TRUE(isExpression(node_schema["param_expr1"][MANDATORY]));
}

TEST(TestExpression, checkExpressionYaml)
{
    YAML::Node node_schema        = YAML::LoadFile(ROOT_DIR + "/test/schema/folder_schema/expression.schema");
    YAML::Node node_schema_wrong  = YAML::LoadFile(ROOT_DIR + "/test/wrong_schema/wrong_expression.schema");
    YAML::Node node_schema_wrong2 = YAML::LoadFile(ROOT_DIR + "/test/wrong_schema/wrong_expression2.schema");

    std::string err_msg;
    ASSERT_TRUE(checkExpression(node_schema["param_expr1"][MANDATORY], node_schema, err_msg));
    ASSERT_FALSE(checkExpression(node_schema_wrong["param_expr1"][MANDATORY], node_schema_wrong, err_msg));
    std::cout << err_msg << std::endl;
    ASSERT_FALSE(checkExpression(node_schema_wrong2["param_expr2"][MANDATORY], node_schema_wrong2, err_msg));
    std::cout << err_msg << std::endl;
}

TEST(TestExpression, evalExpressionYaml)
{
    YAML::Node node_input;
    node_input["enabled"]         = true;
    node_input["disabled"]        = false;
    node_input["param_int"]       = 3;
    node_input["param_double"]    = 3.1;
    node_input["mode"]            = "auto";
    YAML::Node node_schema        = YAML::LoadFile(ROOT_DIR + "/test/schema/folder_schema/expression.schema");
    YAML::Node node_schema_wrong  = YAML::LoadFile(ROOT_DIR + "/test/wrong_schema/wrong_expression.schema");
    YAML::Node node_schema_wrong2 = YAML::LoadFile(ROOT_DIR + "/test/wrong_schema/wrong_expression2.schema");

    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr1"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr2"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr3"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr4"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr5"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr6"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr7"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr8"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr9"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr10"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr11"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr12"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr13"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr14"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr15"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr16"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr17"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr18"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr19"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr20"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr21"][MANDATORY].as<std::string>(), node_input));
    ASSERT_FALSE(evalExpressionBool(node_schema["param_expr22"][MANDATORY].as<std::string>(), node_input));
    ASSERT_TRUE(evalExpressionBool(node_schema["param_expr23"][MANDATORY].as<std::string>(), node_input));

    ASSERT_THROW(evalExpressionBool(node_schema_wrong["param_expr1"][MANDATORY].as<std::string>(), node_input),
                 std::runtime_error);
    ASSERT_THROW(evalExpressionBool(node_schema_wrong2["param_expr2"][MANDATORY].as<std::string>(), node_input),
                 std::runtime_error);
}

TEST(TestExpression, applySchema)
{
    std::vector<std::string> input_yamls{ROOT_DIR + "/test/yaml/expression_input1.yaml",
                                         ROOT_DIR + "/test/yaml/expression_input2.yaml"};
    for (auto input : input_yamls)
    {
        std::cout << "testing " << input << std::endl;
        YamlServer server = YamlServer({SCHEMA_DIR}, input);

        // std::cout << "before: \n" << server.getNode() << std::endl;

        bool succeed = server.applySchema("expression.schema");

        if (succeed)
            std::cout << "resulting node: " << server.getNode() << std::endl;
        else
            std::cout << server.getLog() << std::endl;

        ASSERT_TRUE(succeed);
    }
}

TEST(TestExpression, applySchemaWrong)
{
    std::vector<std::string> input_yamls{ROOT_DIR + "/test/yaml/expression_input_wrong1.yaml",
                                         ROOT_DIR + "/test/yaml/expression_input_wrong2.yaml"};
    for (auto input : input_yamls)
    {
        std::cout << "testing " << input << std::endl;
        YamlServer server = YamlServer({SCHEMA_DIR}, input);

        bool succeed = server.applySchema("expression.schema");

        if (succeed)
            std::cout << "resulting node: " << server.getNode() << std::endl;
        else
            std::cout << server.getLog() << std::endl;

        ASSERT_FALSE(succeed);
    }
}

TEST(TestExpression, isExpressionEmpty)
{
    EXPECT_FALSE(isExpression(""));
    EXPECT_FALSE(isExpression(YAML::Node("")));
    EXPECT_FALSE(isExpression(YAML::Node()));
    EXPECT_FALSE(isExpression(YAML::Load("[1, 2]")));

    std::string empty_str;
    EXPECT_NO_THROW(preProcessExpression(empty_str));
    EXPECT_TRUE(empty_str.empty());
}

TEST(TestExpression, applySchemaExpressionBeforeDefault)
{
    // the expression of 'param_expr' depends on 'mode', declared after it with a default value ('auto')
    YamlServer server({SCHEMA_DIR});

    // mode not defined -> default 'auto' -> param_expr not mandatory
    server.setYaml(YAML::Load("{}"));
    bool succeed = server.applySchema("regression_expression_order");
    if (not succeed) std::cout << server.getLog() << std::endl;
    EXPECT_TRUE(succeed);
    EXPECT_EQ(server.getNode()["mode"].as<std::string>(), "auto");

    // mode 'manual' -> param_expr mandatory
    server.setYaml(YAML::Load("{mode: manual}"));
    EXPECT_FALSE(server.applySchema("regression_expression_order"));

    server.setYaml(YAML::Load("{mode: manual, param_expr: 3}"));
    EXPECT_TRUE(server.applySchema("regression_expression_order"));
}

TEST(TestExpression, applySchemaExpressionStringType)
{
    // 'switch_mode' is a string, although its values may look like booleans or numbers
    YamlServer server({SCHEMA_DIR});

    for (auto mode : std::vector<std::string>{"on", "yes", "2", "auto"})
    {
        server.setYaml(YAML::Load("{switch_mode: " + mode + "}"));
        bool succeed = server.applySchema("regression_expression_string_type");
        if (not succeed) std::cout << server.getLog() << std::endl;
        EXPECT_TRUE(succeed) << "switch_mode: " << mode;
    }

    // 'off' -> param_off mandatory
    server.setYaml(YAML::Load("{switch_mode: off}"));
    EXPECT_FALSE(server.applySchema("regression_expression_string_type"));
    EXPECT_NE(server.getLog().find("Missing mandatory field"), std::string::npos);

    server.setYaml(YAML::Load("{switch_mode: off, param_off: 1}"));
    EXPECT_TRUE(server.applySchema("regression_expression_string_type"));
}

TEST(TestExpression, applySchemaExpressionEvalFails)
{
    // 'mode' is missing, so the expression of 'param' cannot be evaluated
    YamlServer server({SCHEMA_DIR});
    server.setYaml(YAML::Load("{}"));

    EXPECT_FALSE(server.applySchema("regression_expression_eval_fail"));
    std::string log = server.getLog();
    std::cout << log << std::endl;
    EXPECT_NE(log.find("ERROR in 'mode': Missing mandatory field"), std::string::npos);
    EXPECT_NE(log.find("ERROR in 'param': Evaluating schema expression"), std::string::npos);
    EXPECT_EQ(log.find("ERROR in 'param': Missing mandatory field"), std::string::npos);
    EXPECT_FALSE(server.getNode()["param"]);
}

// applies the schema 'expression_values' to the input (YAML text). Returns true if valid.
static bool applyExpressionValues(YamlServer& server, const std::string& input)
{
    server.setYaml(YAML::Load(input));
    bool succeed = server.applySchema("expression_values");
    std::cout << "input: " << input << (succeed ? " -> valid" : " -> NOT valid") << std::endl;
    if (not succeed) std::cout << server.getLog() << std::endl;
    return succeed;
}

TEST(TestExpressionValues, checkSchemaWrong)
{
    std::string err;
    YAML::Node  node_schema = YAML::LoadFile(ROOT_DIR + "/test/wrong_schema/expression_chain.schema");
    EXPECT_FALSE(checkExpression(node_schema["b"][MAX], node_schema, err));
    EXPECT_NE(err.find("chained expressions not supported"), std::string::npos) << err;

    node_schema = YAML::LoadFile(ROOT_DIR + "/test/wrong_schema/expression_self.schema");
    EXPECT_FALSE(checkExpression(node_schema["x"][MAX], node_schema, err));
    EXPECT_NE(err.find("chained expressions not supported"), std::string::npos) << err;

    std::stringstream log;
    EXPECT_FALSE(loadSchema("expression_sequence_default", {ROOT_DIR + "/test/wrong_schema"}, log).IsDefined());
    EXPECT_NE(log.str().find("only allowed for bool and numeric types"), std::string::npos) << log.str();
}

TEST(TestExpressionValues, isValueExpression)
{
    YAML::Node node_schema = YAML::LoadFile(SCHEMA_DIR + "/folder_schema/expression_values.schema");

    EXPECT_TRUE(isValueExpression(node_schema["half"], DEFAULT));
    EXPECT_TRUE(isValueExpression(node_schema["flag"], VALUE));
    EXPECT_FALSE(isValueExpression(node_schema["label"], DEFAULT));  // string: literal
    EXPECT_FALSE(isValueExpression(node_schema["bounded"], DEFAULT));

    EXPECT_FALSE(hasExpression(node_schema["n"]));
    EXPECT_FALSE(hasExpression(node_schema["label"]));
    EXPECT_TRUE(hasExpression(node_schema["idx"]));
    EXPECT_TRUE(hasExpression(node_schema["half"]));
    EXPECT_TRUE(hasExpression(node_schema["flag"]));
    EXPECT_TRUE(hasExpression(node_schema["limited"]));
}

TEST(TestExpressionValues, evalExpressionValue)
{
    YAML::Node node_input = YAML::Load("{n: 3, scale: 0.5, enabled: true}");
    EXPECT_DOUBLE_EQ(evalExpressionValue("$n - 1", node_input), 2);
    EXPECT_DOUBLE_EQ(evalExpressionValue("$n / 2", node_input), 1.5);
    EXPECT_DOUBLE_EQ(evalExpressionValue("$scale * 3", node_input), 1.5);
    EXPECT_DOUBLE_EQ(evalExpressionValue("$enabled", node_input), 1);
    EXPECT_THROW(evalExpressionValue("$foo + 1", node_input), std::runtime_error);
}

TEST(TestExpressionValues, defaultsAndValue)
{
    YamlServer server({SCHEMA_DIR});

    ASSERT_TRUE(applyExpressionValues(server, "{n: 4, enabled: true}"));
    auto node = server.getNode();
    EXPECT_EQ(node["half"].as<int>(), 2);
    EXPECT_DOUBLE_EQ(node["period"].as<double>(), 6.0);
    EXPECT_EQ(node["count"].as<unsigned int>(), 2u);
    EXPECT_EQ(node["tens"].as<int>(), 40);
    EXPECT_DOUBLE_EQ(node["bounded"].as<double>(), 1.5);
    EXPECT_TRUE(node["flag"].as<bool>());
    EXPECT_EQ(node["label"].as<std::string>(), "$literal");
    EXPECT_FALSE(node["idx"]);

    ASSERT_TRUE(applyExpressionValues(server, "{n: 2, enabled: true, scale: 3}"));
    node = server.getNode();
    EXPECT_FALSE(node["flag"].as<bool>());
    EXPECT_DOUBLE_EQ(node["period"].as<double>(), 9.0);
    EXPECT_EQ(node["count"].as<unsigned int>(), 0u);

    // input values instead of the defaults (not computed)
    ASSERT_TRUE(applyExpressionValues(server, "{n: 3, enabled: true, half: 7, count: 1, period: 1.5}"));
    EXPECT_EQ(server.getNode()["half"].as<int>(), 7);

    // VALUE expression: input should be equal to the computed value
    EXPECT_TRUE(applyExpressionValues(server, "{n: 4, enabled: true, flag: true}"));
    EXPECT_FALSE(applyExpressionValues(server, "{n: 4, enabled: true, flag: false}"));
    EXPECT_NE(server.getLog().find("Already defined in schema with a different value"), std::string::npos);
}

TEST(TestExpressionValues, defaultsWrong)
{
    YamlServer server({SCHEMA_DIR});

    // n odd: half = n/2 not integer
    EXPECT_FALSE(applyExpressionValues(server, "{n: 5, enabled: true}"));
    EXPECT_NE(server.getLog().find("ERROR in 'half': Evaluating schema expression for '_default'"), std::string::npos);
    EXPECT_NE(server.getLog().find("is not an integer"), std::string::npos);
    EXPECT_FALSE(server.getNode()["half"]);

    // n < 2: count = n-2 negative for unsigned
    EXPECT_FALSE(applyExpressionValues(server, "{n: 0, enabled: true, idx: 0}"));
    EXPECT_NE(server.getLog().find("ERROR in 'count'"), std::string::npos);

    // scale = 1: period = 3 not in OPTIONS. bounded = 1.5 > scale (literal default, expression bound)
    EXPECT_FALSE(applyExpressionValues(server, "{n: 4, enabled: true, scale: 1}"));
    EXPECT_NE(server.getLog().find("ERROR in 'period': Value 3 computed by the _default expression is not one of"),
              std::string::npos);
    EXPECT_NE(server.getLog().find("ERROR in 'bounded': Value 1.5 out of range [-inf, 1]"), std::string::npos);

    // n > 10: tens = 10*n out of range
    EXPECT_FALSE(applyExpressionValues(server, "{n: 12, enabled: true}"));
    EXPECT_NE(server.getLog().find("ERROR in 'tens': Value 120 out of range [-inf, 100]"), std::string::npos);

    // n missing: the expressions cannot be evaluated (no 'Missing mandatory field' for them)
    EXPECT_FALSE(applyExpressionValues(server, "{enabled: true}"));
    EXPECT_NE(server.getLog().find("ERROR in 'n': Missing mandatory field"), std::string::npos);
    EXPECT_NE(server.getLog().find("ERROR in 'half': Evaluating schema expression"), std::string::npos);
}

TEST(TestExpressionValues, range)
{
    YamlServer server({SCHEMA_DIR});

    // idx in [0, n-1]
    EXPECT_TRUE(applyExpressionValues(server, "{n: 4, enabled: true, idx: 0}"));
    EXPECT_TRUE(applyExpressionValues(server, "{n: 4, enabled: true, idx: 3}"));
    EXPECT_FALSE(applyExpressionValues(server, "{n: 4, enabled: true, idx: 4}"));
    EXPECT_NE(server.getLog().find("ERROR in 'idx': Value 4 out of range [0, 3]"), std::string::npos);
    EXPECT_FALSE(applyExpressionValues(server, "{n: 4, enabled: true, idx: -1}"));  // literal min

    // limited: element-wise in [-scale, scale]
    EXPECT_TRUE(applyExpressionValues(server, "{n: 4, enabled: true, limited: [-2, 0, 2]}"));
    EXPECT_FALSE(applyExpressionValues(server, "{n: 4, enabled: true, limited: [-2, 0, 2.5]}"));
    EXPECT_NE(server.getLog().find("ERROR in 'limited[2]': Value 2.5 out of range [-2, 2]"), std::string::npos);
    EXPECT_TRUE(applyExpressionValues(server, "{n: 4, enabled: true, scale: 3, limited: [-2, 0, 2.5]}"));
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    //::testing::GTEST_FLAG(filter) = "TestTest.DummyTestExample"; // Test only this one
    //::testing::GTEST_FLAG(filter) = "TestTest.*"; // Test only the tests in this group
    return RUN_ALL_TESTS();
}
