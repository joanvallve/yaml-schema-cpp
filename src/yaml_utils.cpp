#include "yaml-schema-cpp/yaml_utils.hpp"

#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <memory>

#include "yaml-schema-cpp/type_check.hpp"
#include "yaml-schema-cpp/filesystem_wrapper.hpp"
#include "yaml-schema-cpp/yaml_schema.hpp"
#include "yaml-schema-cpp/expression.hpp"

// Macros used by compareTrivial() to compare two nodes depending on the type string
/*
 * Used in compareTrivial(): if type is TypeName, returns if node1 and node2 are equal as TypeName (false if
 * they cannot be converted).
 */
#define COMPARE_TYPE(TypeName)                                                                                        \
    if (type == #TypeName)                                                                                            \
    {                                                                                                                 \
        try                                                                                                           \
        {                                                                                                             \
            return node1.as<TypeName>() == node2.as<TypeName>();                                                      \
        }                                                                                                             \
        catch (const std::exception& e)                                                                               \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
    }

#if _EIGEN_FOUND == 1
/*
 * Used in compareTrivial(): if type is "[Eigen::]Vector<size>d" or "[Eigen::]Matrix<size>d", returns if node1
 * and node2 are equal (tolerance 1e-9) as that type (false if they cannot be converted).
 */
#define COMPARE_EIGEN(size)                                                                                           \
    if (type == "Vector" #size "d" or type == "Eigen::Vector" #size "d")                                              \
    {                                                                                                                 \
        try                                                                                                           \
        {                                                                                                             \
            return (node1.as<Eigen::Matrix<double, size, 1> >() - node2.as<Eigen::Matrix<double, size, 1> >())        \
                       .cwiseAbs()                                                                                    \
                       .maxCoeff() < 1e-9;                                                                            \
        }                                                                                                             \
        catch (const std::exception& e)                                                                               \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
    }                                                                                                                 \
    if (type == "Matrix" #size "d" or type == "Eigen::Matrix" #size "d")                                              \
    {                                                                                                                 \
        try                                                                                                           \
        {                                                                                                             \
            return (node1.as<Eigen::Matrix<double, size, size> >() - node2.as<Eigen::Matrix<double, size, size> >())  \
                       .cwiseAbs()                                                                                    \
                       .maxCoeff() < 1e-9;                                                                            \
        }                                                                                                             \
        catch (const std::exception& e)                                                                               \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
    }

/*
 * Used in compareTrivial(): if type is TypeName (dynamic size Eigen type), returns if node1 and node2 have the
 * same size and are equal (tolerance 1e-9) as TypeName (false if they cannot be converted).
 */
#define COMPARE_EIGEN_DYNAMIC(TypeName)                                                                               \
    if (type == #TypeName)                                                                                            \
    {                                                                                                                 \
        try                                                                                                           \
        {                                                                                                             \
            TypeName m1 = node1.as<TypeName>();                                                                       \
            TypeName m2 = node2.as<TypeName>();                                                                       \
            return m1.rows() == m2.rows() and m1.cols() == m2.cols() and                                              \
                   (m1.size() == 0 or (m1 - m2).cwiseAbs().maxCoeff() < 1e-9);                                        \
        }                                                                                                             \
        catch (const std::exception& e)                                                                               \
        {                                                                                                             \
            return false;                                                                                             \
        }                                                                                                             \
    }
#endif

namespace yaml_schema_cpp
{
namespace
{
// Canonical paths of the files currently being followed (and flattened), to detect 'follow' cycles
thread_local std::vector<std::string> follow_stack;

// Adds a followed file to follow_stack during its lifetime. Throws if the file is already there ('follow' cycle).
struct FollowGuard
{
    FollowGuard(const std::string& path_follow)
    {
        std::string canonical_path = filesystem::canonical(path_follow).string();

        auto it = std::find(follow_stack.begin(), follow_stack.end(), canonical_path);
        if (it != follow_stack.end())
        {
            std::string cycle;
            for (; it != follow_stack.end(); it++) cycle += filesystem::path(*it).filename().string() + " -> ";
            cycle += filesystem::path(canonical_path).filename().string();
            throw std::runtime_error("In flattenNode: 'follow' cycle detected: " + cycle);
        }
        follow_stack.push_back(canonical_path);
    }
    ~FollowGuard()
    {
        follow_stack.pop_back();
    }
    FollowGuard(const FollowGuard&)            = delete;
    FollowGuard& operator=(const FollowGuard&) = delete;
};
}  // namespace

void flattenNode(YAML::Node&              node,
                 std::string              current_folder,
                 std::vector<std::string> schema_folders,
                 bool                     is_schema,
                 bool                     override)
{
    switch (node.Type())
    {
        case YAML::NodeType::Map:
            flattenMap(node, current_folder, schema_folders, is_schema, override);
            break;
        case YAML::NodeType::Sequence:
            flattenSequence(node, current_folder, schema_folders, is_schema, override);
            break;
        case YAML::NodeType::Scalar:
        default:
            break;
    }
}

void flattenSequence(YAML::Node&              node,
                     std::string              current_folder,
                     std::vector<std::string> schema_folders,
                     bool                     is_schema,
                     bool                     override)
{
    for (auto node_i : node)
    {
        flattenNode(node_i, current_folder, schema_folders, is_schema, override);
    }
}

void flattenMap(YAML::Node&              node,
                std::string              current_folder,
                std::vector<std::string> schema_folders,
                bool                     is_schema,
                bool                     override)
{
    YAML::Node node_aux;  // Done using copy to preserve order of follow
    for (auto n : node)
    {
        // If follow node --> insert following yamls
        if (n.first.as<std::string>() == "follow")
        {
            insertNodes(node_aux, n.second, current_folder, schema_folders, override);
        }
        // If not follow node --> flatten & add
        else
        {
            flattenNode(n.second, current_folder, schema_folders, is_schema, override);

            // Case schema
            if (is_schema)
            {
                addNodeSchema(node_aux, n.first.as<std::string>(), n.second, override);
            }
            // Case input yaml
            else
            {
                // Relative paths are resolved only for the scalars of this file (map and sequence children were
                // already resolved by flattenNode() above)
                addNodeYaml(node_aux,
                            n.first.as<std::string>(),
                            n.second,
                            override,
                            n.second.IsScalar() ? current_folder : "");
            }
        }
    }

    node = node_aux;
}

void insertNodes(YAML::Node&              node,
                 const YAML::Node&        node_follow,
                 std::string              current_folder,
                 std::vector<std::string> schema_folders,
                 bool                     override)
{
    // sequence of follows --> recursively call insertNodes
    if (node_follow.IsSequence())
    {
        for (auto node_follow_i : node_follow)
        {
            insertNodes(node, node_follow_i, current_folder, schema_folders, override);
        }
    }
    // insert nodes from loaded YAML file
    else
    {
        std::string path_follow_str = node_follow.as<std::string>();
        std::string path_follow;

        // if no extension --> schema
        if (filesystem::path(path_follow_str).extension().empty()) path_follow_str += SCHEMA_EXTENSION;

        // is schema?
        bool following_is_schema = filesystem::path(path_follow_str).extension() == SCHEMA_EXTENSION;

        // following file is schema --> findFileRecursive (throws if not found)
        if (following_is_schema)
        {
            path_follow = findFileRecursive(path_follow_str, schema_folders);
        }
        // following file is regular yaml --> absolute path or relative path to current_folder
        else if (filesystem::path(path_follow_str).extension() == YAML_EXTENSION)
        {
            // NOTE: absolute paths checked explicitly (boost::filesystem appends absolute paths in operator/)
            filesystem::path follow_path(path_follow_str);
            path_follow =
                (follow_path.is_absolute() ? follow_path : filesystem::path(current_folder) / follow_path).string();
        }
        // wrong extension
        else
        {
            throw std::runtime_error("In flattenNode: follow '" + path_follow_str +
                                     "' bad extension, should be '.yaml', '.schema' or empty (assumed '.schema')");
        }
        // file does not exist
        if (not filesystem::exists(path_follow))
        {
            throw std::runtime_error("In flattenNode: the file '" + path_follow + "' does not exists");
        }

        // detect 'follow' cycles (path_follow is in follow_stack while it is loaded and flattened)
        FollowGuard follow_guard(path_follow);

        // load "following" file
        YAML::Node node_child = YAML::LoadFile(path_follow);

        // Recursively flatten the "following" file (its relative paths are relative to its own folder)
        flattenNode(node_child,
                    filesystem::path(path_follow).parent_path().string(),
                    following_is_schema ? schema_folders : std::vector<std::string>{},
                    following_is_schema,
                    override);

        // add all new children to original node
        // NOTE: relative paths of node_child were already resolved by flattenNode() above
        for (auto nc : node_child)
        {
            // Case schema
            if (following_is_schema)
            {
                addNodeSchema(node, nc.first.as<std::string>(), nc.second, override);
            }
            // Case input yaml
            else
            {
                addNodeYaml(node, nc.first.as<std::string>(), nc.second, override);
            }
        }
    }
}

void addNodeYaml(YAML::Node&        node,
                 const std::string& key,
                 const YAML::Node&  value,
                 bool               override,
                 std::string        parent_path)
{
    if (node[key])
    {
        switch (value.Type())
        {
            case YAML::NodeType::Scalar: {
                if (override)
                {
                    node[key] = value;
                }
                else
                {
                    throw std::runtime_error("Trying to add an already existing scalar node.");
                }
                break;
            }
            case YAML::NodeType::Sequence: {
                for (auto value_seq_node : value)
                {
                    node[key].push_back(value_seq_node);
                }
                break;
            }
            case YAML::NodeType::Map: {
                for (auto value_map_node : value)
                {
                    YAML::Node node_key = node[key];
                    addNodeYaml(node_key,
                                value_map_node.first.as<std::string>(),
                                value_map_node.second,
                                override,
                                parent_path);
                }
                break;
            }
            default: {
                throw std::runtime_error("Trying to add a node of type not known.");
            }
        }
    }
    else
    {
        node[key] = value;
    }

    // relative path input case
    if (not parent_path.empty() and node[key].Type() == YAML::NodeType::Scalar)
    {
        std::string value_str = node[key].as<std::string>();
        if (isRelativePath(value_str))
        {
            node[key] = (filesystem::path(parent_path) / filesystem::path(value_str)).string();
        }
    }
}

bool isRelativePath(const std::string& value)
{
    return (value.size() > 1 and value.substr(0, 2) == "./") or (value.size() > 2 and value.substr(0, 3) == "../");
}

std::string findFileRecursive(const std::string& name_with_extension, const std::vector<std::string>& folders)
{
    std::string folders_str = "";
    for (auto folder : folders)
    {
        if (not filesystem::exists(folder))
            folders_str += folder + " -NOT FOUND, ";
        else if (not filesystem::is_directory(folder))
            folders_str += folder + " -NOT A DIRECTORY, ";
        else
        {
            folders_str += folder + ", ";
            std::string last_entry;
            try
            {
                for (auto const& entry : filesystem::recursive_directory_iterator(folder))
                {
                    last_entry = entry.path().string();
                    if (filesystem::is_regular_file(entry) and entry.path().filename().string() == name_with_extension)
                    {
                        return entry.path().string();
                    }
                }
            }
            catch (const std::exception& e)
            {
                throw std::runtime_error("findFileRecursive: error iterating folder '" + folder + "' (last entry: '" +
                                         last_entry + "'): " + e.what());
            }
        }
    }
    if (not folders_str.empty())
    {
        folders_str.pop_back();
        folders_str.back() = '.';
    }
    throw std::runtime_error("File '" + name_with_extension + "' not found in provided folders: " + folders_str);
}

std::string findSchema(std::string name_schema, const std::vector<std::string>& folders, std::ostream& log)
{
    // Check extension
    if (filesystem::path(name_schema).extension().empty())
    {
        name_schema += SCHEMA_EXTENSION;
    }
    else if (filesystem::path(name_schema).extension() != SCHEMA_EXTENSION)
    {
        log << "Wrong schema file extension " << name_schema << ", it should be '" << SCHEMA_EXTENSION << "'\n";
        return "";
    }

    // Find schema file
    try
    {
        return findFileRecursive(name_schema, folders);
    }
    catch (const std::exception& e)
    {
        log << e.what() << std::endl;
        return "";
    }
}

std::vector<std::string> getAllSchemas(const std::vector<std::string>& root_folders)
{
    std::vector<std::string> schemas_found;
    for (auto root_folder : root_folders)
    {
        // skip folders that do not exist (as findFileRecursive() and validateAllSchemas() do)
        if (not filesystem::exists(root_folder) or not filesystem::is_directory(root_folder)) continue;

        for (auto const& entry : filesystem::recursive_directory_iterator(root_folder))
            if (filesystem::is_regular_file(entry) and entry.path().extension() == SCHEMA_EXTENSION)
                schemas_found.push_back(entry.path().filename().string());
    }

    return schemas_found;
}

void writeErrorToLog(std::stringstream& log,
                     const std::string& _acc_field,
                     const YAML::Node   _node_schema,
                     const std::string& _error_message)
{
    log << "ERROR in '" << _acc_field << "': " << _error_message << "\n";
    if (_node_schema.IsDefined())
    {
        log << "Schema specification:\n";
        writeNodeSchemaToLog(log, _acc_field, _node_schema, "  ");
    }
    log << "\n";
}

void writeWarningToLog(std::stringstream& log, const std::string& _acc_field, const std::string& _warning_message)
{
    log << "WARNING in '" << _acc_field << "': " << _warning_message << "\n\n";
}

void writeNodeSchemaToLog(std::stringstream& log,
                          const std::string& _acc_field,
                          const YAML::Node   _node_schema,
                          std::string        _tabs)
{
    if (isSpecification(_node_schema))
    {
        log << _tabs << "DOC: " << _node_schema[DOC] << "\n";
        log << _tabs << "MANDATORY: " << _node_schema[MANDATORY] << "\n";
        if (_node_schema[VALUE]) log << _tabs << "VALUE: " << _node_schema[VALUE] << "\n";
        if (_node_schema[DEFAULT]) log << _tabs << "DEFAULT: " << _node_schema[DEFAULT] << "\n";
        log << _tabs << "TYPE: " << _node_schema[TYPE] << "\n";
        if (_node_schema[MIN]) log << _tabs << "MIN: " << _node_schema[MIN] << "\n";
        if (_node_schema[MAX]) log << _tabs << "MAX: " << _node_schema[MAX] << "\n";
        if (_node_schema[OPTIONS])
        {
            log << _tabs << "OPTIONS:\n";
            _tabs += " ";
            for (auto opt : _node_schema[OPTIONS]) log << _tabs << "- " << opt << "\n";
        }
    }
    else if (_node_schema.IsMap())
    {
        for (auto node_schema_child : _node_schema)
        {
            auto acc_field_child =
                (_acc_field.empty() ? "" : _acc_field + "/") + node_schema_child.first.as<std::string>();
            log << _tabs << acc_field_child << ":\n";
            writeNodeSchemaToLog(log, acc_field_child, node_schema_child.second, _tabs + "  ");
        }
    }
}

std::list<YAML::Node> findNodesWithKey(const YAML::Node root_node, const std::string& key)
{
    std::list<YAML::Node> nodes_with_key;

    if (root_node.IsSequence())
    {
        for (size_t i = 0; i < root_node.size(); i++)
        {
            auto nodes_with_key_i = findNodesWithKey(root_node[i], key);
            nodes_with_key.insert(nodes_with_key.end(), nodes_with_key_i.begin(), nodes_with_key_i.end());
        }
    }
    if (root_node.IsMap())
    {
        if (root_node[key])
        {
            nodes_with_key.push_back(root_node[key]);
        }

        for (auto node_child : root_node)
        {
            auto node_child_with_key = findNodesWithKey(node_child.second, key);
            nodes_with_key.insert(nodes_with_key.end(), node_child_with_key.begin(), node_child_with_key.end());
        }
    }
    return nodes_with_key;
}

std::string sequenceToString(const YAML::Node& node)
{
    if (not node.IsSequence()) throw std::runtime_error("sequenceToString is only for sequence nodes");

    std::string ret("[");
    for (size_t i = 0; i < node.size(); i++)
    {
        if (i > 0) ret += ", ";

        if (not node[i].IsSequence())
            ret += node[i].as<std::string>();
        else
            ret += sequenceToString(node[i]);
    }
    ret += "]";
    return ret;
}

bool isArrayType(const std::string& type_str)
{
    size_t size;
    return isArrayType(type_str, size);
}

bool isArrayType(const std::string& type_str, size_t& size)
{
    size_t pos_open  = type_str.find('[');
    size_t pos_close = type_str.find(']');

    if ((pos_open == std::string::npos) != (pos_close == std::string::npos))
        throw std::runtime_error("isArrayType: type_str (" + type_str + ") contains '[' but not ']' or vice-versa.");

    // not sequence string ('[' not found)
    if (pos_open == std::string::npos) return false;

    if (pos_close < pos_open)
        throw std::runtime_error("isArrayType: type_str (" + type_str + ") contains ']' before '['.");

    // array
    // 0: size not specified
    if (pos_open + 1 == pos_close) size = 0;
    // Return specified size
    else
    {
        std::string size_str = type_str.substr(pos_open + 1, pos_close - pos_open - 1);
        if (size_str.find_first_not_of("0123456789") != std::string::npos)
            throw std::runtime_error("isArrayType: type_str (" + type_str +
                                     ") array size should be a positive integer or empty.");
        size = std::stoul(size_str);
    }

    return true;
}

bool isDerivedType(const std::string& type_str)
{
    return getLowestElementType(type_str) == "derived";
}

std::string getLowerElementType(const std::string type_str)
{
    size_t pos_open  = type_str.find('[');
    size_t pos_close = type_str.find(']');

    if ((pos_open == std::string::npos) != (pos_close == std::string::npos))
        throw std::runtime_error("getLowerElementType: type_str (" + type_str +
                                 ") contains '[' but not ']' or vice-versa.");

    if (pos_open == std::string::npos) return type_str;

    // remove from first [ to first ]
    return type_str.substr(0, pos_open) + type_str.substr(pos_close + 1, type_str.size() - pos_close - 1);
}

std::string getLowestElementType(const std::string type_str)
{
    size_t pos_open  = type_str.find('[');
    size_t pos_close = type_str.find(']');

    if ((pos_open == std::string::npos) != (pos_close == std::string::npos))
        throw std::runtime_error("getLowestElementType: type_str (" + type_str +
                                 ") contains '[' but not ']' or vice-versa.");

    if (pos_open == std::string::npos) return type_str;

    // remove from first '[' to the end
    return type_str.substr(0, pos_open);
}

std::string getCheckType(const YAML::Node& node)
{
    if (not node[TYPE]) throw std::runtime_error("getCheckType: node does not have " + TYPE + " key.");

    // if does not start by "derived", return TYPE
    if (node[TYPE].as<std::string>().size() < std::string("derived").size() or
        node[TYPE].as<std::string>().substr(0, std::string("derived").size()) != "derived")
        return node[TYPE].as<std::string>();

    // If TYPE starts by "derived" substitute by BASE
    if (not node[BASE]) throw std::runtime_error("getCheckType: node does not have " + BASE + " key.");

    return node[BASE].as<std::string>() +
           node[TYPE].as<std::string>().substr(std::string("derived").size(),
                                               node[TYPE].as<std::string>().size() - std::string("derived").size());
}

bool compareNodesAutoType(const YAML::Node& node1, const YAML::Node& node2)
{
    // Both undefined --> equal
    if (node1.IsDefined() != node2.IsDefined()) return false;
    if (not node1.IsDefined()) return true;

    // Both null --> equal
    if (node1.IsNull() != node2.IsNull()) return false;
    if (node1.IsNull()) return true;

    // Different types
    if (node1.IsScalar() != node2.IsScalar()) return false;
    if (node1.IsSequence() != node2.IsSequence()) return false;
    if (node1.IsMap() != node2.IsMap()) return false;

    // Scalar --> compare
    if (node1.IsScalar())
    {
        // try as int (1e3 == 1000 but strings are not the same)
        if (tryNodeAs(node1, "int") and tryNodeAs(node2, "int")) return node1.as<int>() == node2.as<int>();
        // try as double (1 == 1.000 but strings are not the same)
        if (tryNodeAs(node1, "double") and tryNodeAs(node2, "double")) return node1.as<double>() == node2.as<double>();
        // try as string
        return node1.as<std::string>() == node2.as<std::string>();
    }
    // Sequence --> compare sizes & call compareNodesAutoType recursively
    if (node1.IsSequence())
    {
        if (node1.size() != node2.size()) return false;

        for (size_t i = 0; i < node1.size(); i++)
            if (not compareNodesAutoType(node1[i], node2[i])) return false;

        // all equal
        return true;
    }
    // Map --> compare keys & call compareNodesAutoType recursively
    if (node1.IsMap())
    {
        if (node1.size() != node2.size()) return false;

        for (auto node1_child : node1)
        {
            // key not found
            if (not node2[node1_child.first.as<std::string>()]) return false;
            // element not equal
            if (not compareNodesAutoType(node1_child.second, node2[node1_child.first.as<std::string>()])) return false;
        }
        // all equal
        return true;
    }

    // not map, sequence or scalar?
    throw std::runtime_error("compareNodesAutoType: unknown node type!");
    return false;
}

bool compare(const YAML::Node&               node1,
             const YAML::Node&               node2,
             const std::string&              type,
             const std::vector<std::string>& folders_schema)
{
    if (not node1.IsDefined() or node1.IsNull() or not node2.IsDefined() or node2.IsNull()) return false;

    // sequences if array type, and same size as array type (if specified)
    if (not checkSizes(node1, type)) return false;
    if (not checkSizes(node2, type)) return false;

    // array type --> call recursively compare
    if (isArrayType(type))
    {
        // same size
        if (node1.size() != node2.size()) return false;

        // compare all elements
        for (size_t i = 0; i < node1.size(); i++)
        {
            if (not compare(node1[i], node2[i], getLowerElementType(type), folders_schema)) return false;
        }
        return true;
    }
    // scalar
    else
    {
        if (isTrivialType(type))
            return compareTrivial(node1, node2, type);
        else
            return compareNonTrivial(node1, node2, type, folders_schema);
    }
}

bool compareTrivial(const YAML::Node& node1, const YAML::Node& node2, const std::string& type)
{
    if (not node1.IsDefined() or node1.IsNull() or not node2.IsDefined() or node2.IsNull()) return false;

    COMPARE_TYPE(bool)
    COMPARE_TYPE(char)
    COMPARE_TYPE(int)
    COMPARE_TYPE(unsigned int)
    COMPARE_TYPE(long int)
    COMPARE_TYPE(long unsigned int)
    COMPARE_TYPE(float)
    COMPARE_TYPE(double)
    COMPARE_TYPE(std::string)
    {
        using std::string;
        COMPARE_TYPE(string)
    }
#if _EIGEN_FOUND == 1
    COMPARE_EIGEN_DYNAMIC(Eigen::VectorXd)
    COMPARE_EIGEN_DYNAMIC(Eigen::MatrixXd)

    COMPARE_EIGEN(1)
    COMPARE_EIGEN(2)
    COMPARE_EIGEN(3)
    COMPARE_EIGEN(4)
    COMPARE_EIGEN(5)
    COMPARE_EIGEN(6)
    COMPARE_EIGEN(7)
    COMPARE_EIGEN(8)
    COMPARE_EIGEN(9)
    COMPARE_EIGEN(10)
    {
        using namespace Eigen;
        COMPARE_EIGEN_DYNAMIC(VectorXd)
        COMPARE_EIGEN_DYNAMIC(MatrixXd)
    }
#endif

    throw std::runtime_error("compareTrivial() not implemented for type " + type);
}

bool compareNonTrivialSchema(const YAML::Node&               node1,
                             const YAML::Node&               node2,
                             const YAML::Node&               node_schema,
                             const std::vector<std::string>& folders_schema)
{

    if (isSpecification(node_schema))
    {
        // If one defined and not the other --> not equal
        if (node1.IsDefined() != node2.IsDefined()) return false;

        // Compare if MANDATORY or if both node1 and node2 are defined
        // (expression MANDATORY cannot be evaluated here, considered as optional)
        bool mandatory = not isExpression(node_schema[MANDATORY]) and node_schema[MANDATORY].as<bool>();
        if (mandatory or (node1.IsDefined() and node2.IsDefined()))
            return compare(node1, node2, node_schema[TYPE].as<std::string>(), folders_schema);
    }
    // IGNORE schema nodes (see isIgnore()) are not compared
    else if (node_schema.IsMap())
    {
        // a scalar cannot be compared with a map schema
        if ((node1.IsDefined() and node1.IsScalar()) or (node2.IsDefined() and node2.IsScalar())) return false;

        for (auto node_schema_child : node_schema)
        {

            YAML::Node node1_child = node1[node_schema_child.first.as<std::string>()]
                                         ? node1[node_schema_child.first.as<std::string>()]
                                         : YAML::Node(YAML::NodeType::Undefined);
            YAML::Node node2_child = node2[node_schema_child.first.as<std::string>()]
                                         ? node2[node_schema_child.first.as<std::string>()]
                                         : YAML::Node(YAML::NodeType::Undefined);

            if (not compareNonTrivialSchema(node1_child, node2_child, node_schema_child.second, folders_schema))
                return false;
        }
    }
    return true;
}

bool compareNonTrivial(const YAML::Node&               node1,
                       const YAML::Node&               node2,
                       const std::string&              type,
                       const std::vector<std::string>& folders_schema)
{
    if (not node1.IsDefined() or node1.IsNull() or not node2.IsDefined() or node2.IsNull()) return false;

    // Find schema file
    std::stringstream log_find_schema;
    auto              path_schema = findSchema(type, folders_schema, log_find_schema);
    if (path_schema.empty()) return false;

    // Load schema yaml and flatten (include all nodes indicated with "follow")
    YAML::Node node_schema;
    try
    {
        node_schema = YAML::LoadFile(path_schema);
        flattenNode(node_schema, filesystem::path(path_schema).parent_path().string(), folders_schema, true, true);
    }
    catch (const std::exception& e)
    {
        return false;
    }

    // compare following schema node
    return compareNonTrivialSchema(node1, node2, node_schema, folders_schema);
}

std::string getZeroString(const std::string& type)
{
    size_t size;
    // array type --> call recursively setZero
    if (isArrayType(type, size))
    {
        if (size == 0) size = 3;  // arbitrary size if not specified
        auto        lower_type  = getLowerElementType(type);
        std::string zero_string = "[";
        for (size_t i = 0; i < size; i++)
        {
            zero_string += getZeroString(lower_type);
            if (i < size - 1) zero_string += ", ";
        }
        zero_string += "]";
        return zero_string;
    }
    // not array
    else
    {
        if (type == "bool") return "false";
        if (type == "int" or type == "unsigned int" or type == "long int" or type == "long unsigned int") return "0";
        if (type == "float" or type == "double") return "0.0";
        if (type == "char") return "A";
        if (type == "string" or type == "std::string") return "whatever";
#if _EIGEN_FOUND == 1
        if (type == "VectorXd" or type == "Eigen::VectorXd") return "[0.0, 0.0, 0.0]";
        if (type == "MatrixXd" or type == "Eigen::MatrixXd") return "[[3, 2], [0.0, 0.0, 0.0, 0.0, 0.0, 0.0]]";

        for (auto i = 1; i <= 10; i++)
        {
            if (type == "Vector" + std::to_string(i) + "d" or type == "Eigen::Vector" + std::to_string(i) + "d")
            {
                std::string string_ret = "[0.0";
                for (auto j = 2; j <= i; j++) string_ret += ", 0.0";
                string_ret += "]";

                return string_ret;
            }

            if (type == "Matrix" + std::to_string(i) + "d" or type == "Eigen::Matrix" + std::to_string(i) + "d")
            {
                std::string string_ret = "[0.0";
                for (auto j = 2; j <= i * i; j++) string_ret += ", 0.0";
                string_ret += "]";

                return string_ret;
            }
        }
#endif
    }
    return "type unknown!";
}

}  // namespace yaml_schema_cpp
