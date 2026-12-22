# YAML Schema CPP library

The *yaml-schema-cpp* is a C++ library for specification and validation of YAML files.
This is a useful feature for C++ applications where the configuration is done via YAML files. 
Relegating the validation/completion of input YAML files to *yaml-schema-cpp* allows the code to be free of checkings, 
exceptions and error messages about missing parameters, wrong types, etc.

In *yaml-schema-cpp*, the specification is stated in **schema** files. The schemas can specify the following:
- Structure and fields.
- Documentation of each field.
- Type of the field (allowing custom classes).
- Fields can be mandatory or optional.
- Default values can be specified for optional fields.
- The values can be limited to a set of options.
- Numeric values can be limited to a range.
- Keys not in the schema are reported (as errors, or as warnings).
- Use of polymorphism in type checking.
- Expressions depending on other parameters (in `_mandatory`, `_default`, `_value`, `_min` and `_max`).

Also, an executable **yaml_template_generator** is provided to automatically generate template YAML files from schema files. 
Offering YAML templates for our application will facilitate its usage and reduce user errors, improving the user experience.

This library uses [exprtk](http://www.partow.net/programming/exprtk/index.html) as expressions interpreter. The file "exprtk.hpp" is redistributed without modifications, under the MIT license.

# Installation

**Requirements:** C++11 or newer and cmake 3.16 or newer.
By default, the newest C++ standard supported by the compiler (up to C++23) is used. Use `-DCMAKE_CXX_STANDARD=<N>` to
choose another one.

The library is periodically tested (Debug and Release, with and without Eigen) with C++11, 14, 17, 20 and 23 in Ubuntu
20.04 (except C++23), 22.04, 24.04 and 26.04.

## Dependencies

**1. Boost::Filesystem (if C++ < 17)**

```bash
sudo apt-get install libboost-filesystem-dev
```

**2. Eigen 3 (OPTIONAL)**

```bash
sudo apt install libeigen3-dev
```

**3. yaml-cpp (minimum required 0.7)**

In ubuntu from 22.04, it can be installed via apt:

```bash
sudo apt install libyaml-cpp-dev
```
In previous ubuntu distributions, it has to be installed from source:

```bash
git clone https://github.com/jbeder/yaml-cpp.git
cd yaml-cpp
mkdir -pv build
cd build
cmake -DCMAKE_BUILD_TYPE=release -DCMAKE_CXX_FLAGS=-fPIC ..
make
sudo make install
```

## Clone and compile

```bash
git clone -b main https://gitlab.iri.upc.edu/labrobotica/algorithms/yaml-schema-cpp.git
cd yaml-schema-cpp
mkdir build
cd build
cmake ..
make -j4
sudo make install
```
You can run the tests with `ctest -j4` (they are built unless `-DBUILD_TESTS=OFF`), and uninstall with
`sudo make uninstall`.

## Use it in your CMake project

```cmake
find_package(yaml-schema-cpp REQUIRED)
target_link_libraries(my_target yaml-schema-cpp::yaml-schema-cpp)
```

## Documentation

If [doxygen](https://www.doxygen.nl) is installed (`sudo apt install doxygen`), the API documentation can be generated
from the build folder with:

```bash
make doc
```

and then opened at `build/doc/html/index.html`. Configure with `cmake -DBUILD_DOC=ON ..` to generate it also with `make`.

# Using `yaml_schema_cpp`

## The `.schema` file

The specifications are contained in schema files.
Schema files are YAML files as well, but they have the extension `.schema`.
A schema reproduces the structure of the input YAML files (the same keys and nesting of maps), and specifies each
parameter with a map of *schema fields*, keys starting with `_`: `_type`, `_mandatory` and `_doc` are required, and
`_default`, `_value`, `_options`, `_min`, `_max` and `_base` are optional.
A map containing the three required fields is a parameter specification. A map without any schema field just gives
structure (it contains other maps or specifications), and a map with some schema fields but not the three required ones
is an error. Instead of a map, a parameter can be `_ignore` (not checked, see below); any other scalar is an error.


The following is a toy example of a schema file for input YAML files describing houses:
```yaml
owners:
  _mandatory: true
  _type: string[]
  _doc: "Names of the owners"
floors:
  _mandatory: true
  _type: int
  _min: 1
  _doc: "Number of floors"
entrance_floor:
  _mandatory: false
  _type: int
  _default: 0
  _max: $floors - 1
  _doc: "Floor of the main entrance"
location:
  _mandatory: true
  _type: Eigen::Vector2d
  _doc: "Coordinates of the house (m)"
country:
  _mandatory: false
  _type: string
  _value: "Spain"
  _doc: "Country, fixed in this schema"
heating:
  source:
    _mandatory: false
    _type: string
    _default: "gas"
    _options: ["gas", "electric", "none"]
    _doc: "Heating source"
  power:
    _mandatory: $source == 'electric'
    _type: double
    _min: 0
    _doc: "Power of the electric heating (W)"
kitchen:
  follow: Kitchen.schema
garden:
  _mandatory: false
  _type: Garden
  _default:
    follow: default_garden.yaml
  _doc: "Garden, specified in Garden.schema"
bedrooms:
  _mandatory: true
  _type: derived[]
  _base: Room
  _doc: "Bedrooms, each one of a type derived from Room"
```

A valid input YAML file for this schema could be:
```yaml
owners: ["Alice", "Bob"]
floors: 2
location: [41.39, 2.11]
heating:
  source: electric
  power: 2000
kitchen:
  oven: "XYZ-300"       # as specified in Kitchen.schema
bedrooms:
  - type: DoubleRoom    # specified in DoubleRoom.schema, derived from Room
    area: 14
```
Applying the schema adds `entrance_floor: 0`, `country: "Spain"` and the `garden` of `default_garden.yaml`.

The schema fields are described below. The schema pieces in each description show only the relevant fields.

### `_type`
A **string** specifying which type the input field should be. 
The `_type` can be:
- Trivial types (`bool`, `char`, `int`, `unsigned int`, `long int`, `long unsigned int`, `float`, `double`, `string`
  or `std::string`).
- Eigen types, if the Eigen library was found: `Eigen::Vector<N>d` and `Eigen::Matrix<N>d` (`N` from 1 to 10),
  `Eigen::VectorXd` and `Eigen::MatrixXd`. The prefix `Eigen::` is optional. In the input, they are a sequence of the
  entries in row-major order (e.g. `[1, 0, 0, 1]` for a `Matrix2d`), or `[[rows, cols], [entries...]]`. Types with a
  dynamic size also accept an empty sequence.
- Custom types: The input field can be a custom type defined in the corresponding schema file.
- "derived": The input field can be a custom type deriving from a specified base class (see `_base`).

If the type string ends with `[]`, the input field is specified to be a sequence (empty sequences are valid), and with
`[N]` a sequence of exactly `N` elements. They can be nested: e.g. `int[][3]` is a sequence of sequences of 3
integers.

Note that null values (e.g. `key:` without value) are not accepted for string types. Use `''` for an empty string.

### `_mandatory`
A **bool** value or expression (see below) specifying if the input field is required or just optional.

### `_doc`
A **string** with a brief documentation.

### `_default` (optional)
In case the input field is missing and not mandatory, the field is added with the `_default` value in the input yaml
node. It is not allowed if `_mandatory` is `true`; if `_mandatory` is an expression, the default is added when the
expression is false.
For `bool` and numeric types, it can be an expression (see below).
When the schema is loaded, the `_default` is checked against `_type` (or `_base` for "derived" types), `_options`, `_min`
and `_max`. A `_default` of a custom type is completed with the defaults of its schema.

```yaml
entrance_floor:
  _mandatory: false
  _type: int
  _doc: "entrance floor number"
  _default: 0           # added if not in the input
```

### `_value` (optional)
Specify the value in the schema file: the field is added to the input with this value, and the input can only
contain the field with this same value. This is useful for derived classes, to specify some parameters of its base
class. `_mandatory` should be `false`.
For `bool` and numeric types, it can be an expression (see below). It is checked as `_default`.

```yaml
country:
  _mandatory: false
  _type: string
  _doc: "country is defined as 'Spain'. Not configurable."
  _value: "Spain"       # added to the input, which can only contain this same value
```

### `_options` (optional)
A sequence of accepted values. Each option should be a valid value of `_type` (or `_base` for "derived" types), and
`_default` and `_value` (if not expressions) should be one of them.

```yaml
source:
  _mandatory: true
  _type: string
  _doc: "type of energy source"
  _options: ["gas", "electric", "none"]
```

### `_min` and `_max` (optional)
Inclusive bounds for numeric types (`int`, `unsigned int`, `long int`, `long unsigned int`, `float`, `double`) and
sequences of them, checked element-wise. They are independent, so a one-sided bound needs only one of them. A value
outside fails with `Value <v> out of range [<min>, <max>]`; NaN is outside any range. Values are compared in the
field's type, so hex and octal integers compare as the numbers they are read as. The schema is invalid if they are used
with any other type, if a bound is not a value of the field's type (or is NaN), if `_min` is greater than `_max`, or if
`_default` or `_value` is outside the range. Each bound can also be an expression (see below), evaluated when
the schema is applied: then those checks are done with the resulting value.

```yaml
floors:
  _type: int
  _mandatory: true
  _doc: "Number of floors"
  _min: 1               # at least 1
```

### `_base` (required if `_type` is "derived")
The base class that the input field type should inherit from. This checks the input against the base class schema.
The input should be a map with the key `type`, the name of its schema, and it is checked against both that schema and
the schema of `_base`.

```yaml
bedrooms:
  _mandatory: true
  _type: derived[]      # sequence of maps, each one with a 'type' derived from Room
  _base: Room           # each element is also checked against Room.schema
  _doc: "Bedrooms, each one of a type derived from Room"
```

### `_ignore`
Written as the value of a parameter, instead of its specification. The parameter is known but not checked: in the
input it can contain anything (scalar, sequence or map) or be missing, it is not added if missing and its contents are
not reported as unknown keys. This is useful to check a part of an input file, with unknown keys as errors, without
specifying everything in it. It is not included in the YAML templates, and it cannot be used in expressions.

```yaml
plugins: _ignore        # anything, checked elsewhere
```

### The `follow` key
In schema files, the key `follow` is interpreted as a copy-paste of the contents of another file (either `.schema` or
`.yaml`) in the map containing it. Its value can be a file or a sequence of files.
- A `.schema` file (the extension can be omitted) is searched for (by name) in the schema folders.
- A `.yaml` file is a path, absolute or relative to the folder of the file containing the `follow`.

Input files can also use `follow`, but only for `.yaml` files (see below).

If a key is defined more than once (e.g. in the map and in a followed file), the maps are merged and a repeated
specification is overwritten by the later one in the file (for input files, see below). With `override = false` (see the
`YamlServer` constructor below), a repeated specification is an error.

In schema files, `follow` can also be used in the values of `_default`, `_value` and `_options` of custom types (maps),
to take them from a `.yaml` file.

```yaml
kitchen:
  follow: Kitchen.schema               # the specifications of the kitchen are in Kitchen.schema
garden:
  _mandatory: false
  _type: Garden
  _default:
    follow: default_garden.yaml        # the default garden is in default_garden.yaml
  _options:
    - follow: small_garden.yaml
    - follow: big_garden.yaml
  _doc: "Garden, specified in Garden.schema"
```

### Expressions
We allow the use of [exprtk](http://www.partow.net/programming/exprtk/index.html) expressions in the `_mandatory`,
`_default`, `_value`, `_min` and `_max` fields. They are evaluated with the values of the input file when the schema
is applied. There are some rules for the expressions:
1. It should start by a `$` symbol.
2. All parameters involved in an expression have to be at the same level of the specified node (they can be declared before or after it).
3. All parameters involved in an expression have to be mandatory at all cases (i.e. true, not an expression) or have a default value defined.
   They should be of type `bool`, numeric, `char` or string (`char` and strings are compared with strings in single
   quotes, e.g. `mode == 'auto'`). They cannot have expressions themselves (in any of the fields above), so expressions
   cannot be chained.
4. The exprtk syntax has to be followed (see [exprtk readme](https://www.partow.net/programming/exprtk/code/readme.txt) for more information).
5. In `_mandatory`, the result of the expression will be casted to `bool`. If the result is a numeric value, it will be converted to `true` except for 0 (`false`).
6. In `_default` and `_value`, expressions are only allowed for `bool` and numeric types (not sequences). For other
   types, a value starting with `$` is not an expression: e.g. it is a literal string for string types.
7. In `_default`, `_value`, `_min` and `_max`, the result is converted to the type of the field: `bool` (0 is
   `false`), integer types (the result should be an integer, e.g. use `floor()` or `round()`, not negative for unsigned
   types and inside the limits of the type) or floating point (not NaN). Otherwise, applying the schema fails.
8. The value computed for `_default` or `_value` is checked against `_options`, `_min` and `_max`.

Some examples of expressions:
```yaml
  _mandatory: $mode == 'auto'            # assuming 'mode' is a string parameter with mandatory=true
  _mandatory: $enabled                   # assuming 'enabled' is a bool parameter with mandatory=true
  _mandatory: $n_threads > 0             # assuming 'n_threads' is a int/double parameter with mandatory=true
  _mandatory: $enabled and not(disabled) # assuming 'enabled' and 'disabled' are bool parameters with mandatory=true
  _max: $n_cells - 1                     # assuming 'n_cells' is an int parameter with mandatory=true
  _default: $period * 2                  # assuming 'period' is a double parameter with a default value
  _default: $floor(n_cells / 2)          # in an int field, the result has to be an integer
  _value: $enabled and n_threads > 1     # in a bool field
```

In the YAML templates (see below), an expression `_default` is written in the comment (`DEFAULT <expression>`) and the
value is the first option or a zero value.

## C++ API: Load and check YAML inputs

The class `YamlServer` centralizes all the *yaml-schema-cpp* functionalities.
In your C++ code, you should instantiate an object of this type to load and check the input YAML files.

```c++
std::vector<std::string> schema_folders{"/some/path/containing/schema/files"};
YamlServer server = YamlServer(schema_folders, "another/path/containing/the/input.yaml");

bool succeed = server.applySchema("requirements");  // name of the schema, with or without ".schema"

if (not succeed)
  std::cout << server.getLog() << std::endl;

YAML::Node input_node = server.getNode();
```

Or, if you have more than one yaml file to load:

```c++
YamlServer server = YamlServer({"one/path/with/schemas","another/path/with/schemas","yet/another/path/with/schemas"});

server.loadYaml("path/to/input1.yaml");

if (not server.applySchema("requirements.schema"))
  std::cout << server.getLog() << std::endl;

YAML::Node input_node_1 = server.getNode();

server.loadYaml("path/to/input2.yaml");

if (not server.applySchema("other_requirements.schema"))
  std::cout << server.getLog() << std::endl;

YAML::Node input_node_2 = server.getNode();
```

If the input yaml file is not validated, `YamlServer::applySchema()` returns false and the errors found are reported with `YamlServer::getLog()`.
Applying a schema completes the input node (`YamlServer::getNode()`) with the `_default` and `_value` of the missing fields.

Other `YamlServer` methods:
- `setYaml(node)`: sets the input from a `YAML::Node` instead of loading a file.
- `addFolderSchema(folder)`: adds folders where the schema files are searched (recursively).
- The constructors take a last argument `override` (default `true`): if `false`, keys defined more than once with
  `follow` are an error instead of being overwritten.

The library also provides free functions, such as `loadSchema()` (load, flatten and check a schema),
`validateAllSchemas()` (check all schemas in some folders), `applySchema()`, and `generateYaml()` and
`generateTemplate()` (see the YAML template generator below). See the API documentation for all of them.

Keys of the input that the schema does not list, such as a misspelled optional key, are errors:
`Unknown key, not in schema '<name>'`. Only the keys the input file itself contains are checked, not those added from
`_default` or `_value`. Maps typed by another schema are checked against it, sequences element by element, and a
"derived" type against both its own schema and its `_base`, plus the key `type`. To validate a file only partly, for
instance against a base schema first, call `applySchema(name_schema, false)`: unknown keys are then written to the log
as warnings and do not fail the validation. The free function `yaml_schema_cpp::applySchema()` takes the same flag,
`error_on_unknown_keys`, as its last argument.

The log output will be something like this (`applySchema("Example.schema", false)`, so the unknown key `parm7` is a warning):

```
-----------------------------
LOG OUTPUT OF applySchema
  yaml file: input.yaml
  schema: Example.schema
  folders_schema: ../schema, 
-----------------------------

schema file found: ../schema/Example.schema
ERROR in 'map1/param2': Wrong value. Allowed values defined in OPTIONS.
Schema specification:
  DOC: some doc
  MANDATORY: true
  TYPE: string
  OPTIONS:
   - what
   - the
   - hell

ERROR in 'map1/param3': Wrong type, should be double

ERROR in 'param4': Missing mandatory field (_mandatory: true).
Schema specification:
  DOC: some doc
  MANDATORY: true
  TYPE: string

ERROR in 'param5[1]': Wrong type, should be int

ERROR in 'param6': Already defined in schema with a different value. Not allowed to be changed.
Schema specification:
  DOC: some doc
  MANDATORY: false
  VALUE: 3.14
  TYPE: double

WARNING in 'parm7': Unknown key, not in schema 'Example.schema'
```

## The `.yaml` file

The `.yaml` file is the user input file that will be checked against the specifications defined in `.schema` file(s).
It should be a regular YAML file.
The following features are included in the library:

### `follow` 
Analogously to schemas, the user can specify that some part of a YAML file is defined in a different YAML file.
Use the key `follow` to provide the path of the file to be copy-pasted, absolute or relative to the folder of the file
containing the `follow`. The file should have the extension `.yaml`. Note: `follow` can be used recursively.

If a key is defined more than once (e.g. in the map and in a followed file), the maps are merged, the sequences are
concatenated and a repeated scalar is overwritten by the later one in the file. With `override = false` (see the
`YamlServer` constructor above), a repeated scalar is an error.

### Relative paths
This library handles relative paths parameters. In case a string value starts by `./` or `../`, it is interpreted as a
path relative to the folder of the YAML file containing it, and that folder is prepended to it.
This is useful in case of using `follow` to a YAML in a different folder that contains a path parameter.
Relative paths are only resolved in input YAML files (and in YAML files followed from schemas), not in values written in
`.schema` files.

### Tree structure
This library is intended to be used to validate a given YAML file with parameters. Then, loops are not supported in the input YAML file. It is assumed to have tree structure. Note that `follow` copies the content of the other file, so multiple `follow` instances to the same file are supported. A `follow` cycle (a file that follows, directly or indirectly, itself) raises an error.

# YAML template generator

We provide the executable `yaml_template_generator` to generate automatically YAML input files containing the 
fields and structure, types, documentation, etc. specified in the schema files. Call it with:

```bash
yaml_template_generator schema_name schema_folders output_file
```

**`schema_name`**: Schema to be applied (just its name, without path or extension).

**`schema_folders`**: Path to the folder(s) that contains all the schema files (they are searched recursively). Provide more than one folder with '[path1 path2 ...]'.

**`output_file`**: (OPTIONAL) Path and name of the output file. If not provided, it will be `$HOME/<schema_name>_template.yaml` (requires `$HOME` to be defined).

**NOTE 1:** Paths can be absolute (starting by '/') or relative. Schema folders can also start by '~'.

**NOTE 2:** `output_file` will be modified to avoid overriding existing files.
