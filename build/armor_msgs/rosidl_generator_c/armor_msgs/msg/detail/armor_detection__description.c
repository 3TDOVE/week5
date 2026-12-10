// generated from rosidl_generator_c/resource/idl__description.c.em
// with input from armor_msgs:msg/ArmorDetection.idl
// generated code does not contain a copyright notice

#include "armor_msgs/msg/detail/armor_detection__functions.h"

ROSIDL_GENERATOR_C_PUBLIC_armor_msgs
const rosidl_type_hash_t *
armor_msgs__msg__ArmorDetection__get_type_hash(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static rosidl_type_hash_t hash = {1, {
      0x12, 0x32, 0x3f, 0xdd, 0xa6, 0x8f, 0x63, 0x28,
      0x53, 0x84, 0xec, 0x7a, 0x82, 0x64, 0x7f, 0x64,
      0x84, 0x4f, 0xe1, 0xe7, 0x9f, 0x1f, 0x59, 0x08,
      0x17, 0xd1, 0x69, 0xc5, 0xad, 0xc7, 0x81, 0xed,
    }};
  return &hash;
}

#include <assert.h>
#include <string.h>

// Include directives for referenced types
#include "armor_msgs/msg/detail/armor__functions.h"
#include "builtin_interfaces/msg/detail/time__functions.h"
#include "std_msgs/msg/detail/header__functions.h"
#include "geometry_msgs/msg/detail/point32__functions.h"

// Hashes for external referenced types
#ifndef NDEBUG
static const rosidl_type_hash_t armor_msgs__msg__Armor__EXPECTED_HASH = {1, {
    0x67, 0x47, 0x22, 0xf4, 0x21, 0x58, 0x32, 0xec,
    0xe5, 0x92, 0xb7, 0xd0, 0x40, 0x61, 0xea, 0x3f,
    0xf0, 0x0f, 0xf3, 0xa8, 0x0c, 0x6e, 0x61, 0xa9,
    0x53, 0x73, 0xf7, 0x76, 0xc2, 0x2c, 0x3a, 0x3a,
  }};
static const rosidl_type_hash_t builtin_interfaces__msg__Time__EXPECTED_HASH = {1, {
    0xb1, 0x06, 0x23, 0x5e, 0x25, 0xa4, 0xc5, 0xed,
    0x35, 0x09, 0x8a, 0xa0, 0xa6, 0x1a, 0x3e, 0xe9,
    0xc9, 0xb1, 0x8d, 0x19, 0x7f, 0x39, 0x8b, 0x0e,
    0x42, 0x06, 0xce, 0xa9, 0xac, 0xf9, 0xc1, 0x97,
  }};
static const rosidl_type_hash_t geometry_msgs__msg__Point32__EXPECTED_HASH = {1, {
    0x2f, 0xc4, 0xdb, 0x7c, 0xae, 0x16, 0xa4, 0x58,
    0x2c, 0x79, 0xa5, 0x6b, 0x66, 0x17, 0x3a, 0x8d,
    0x48, 0xd5, 0x2c, 0x7d, 0xc5, 0x20, 0xdd, 0xc5,
    0x5a, 0x0d, 0x4b, 0xcf, 0x2a, 0x4b, 0xfd, 0xbc,
  }};
static const rosidl_type_hash_t std_msgs__msg__Header__EXPECTED_HASH = {1, {
    0xf4, 0x9f, 0xb3, 0xae, 0x2c, 0xf0, 0x70, 0xf7,
    0x93, 0x64, 0x5f, 0xf7, 0x49, 0x68, 0x3a, 0xc6,
    0xb0, 0x62, 0x03, 0xe4, 0x1c, 0x89, 0x1e, 0x17,
    0x70, 0x1b, 0x1c, 0xb5, 0x97, 0xce, 0x6a, 0x01,
  }};
#endif

static char armor_msgs__msg__ArmorDetection__TYPE_NAME[] = "armor_msgs/msg/ArmorDetection";
static char armor_msgs__msg__Armor__TYPE_NAME[] = "armor_msgs/msg/Armor";
static char builtin_interfaces__msg__Time__TYPE_NAME[] = "builtin_interfaces/msg/Time";
static char geometry_msgs__msg__Point32__TYPE_NAME[] = "geometry_msgs/msg/Point32";
static char std_msgs__msg__Header__TYPE_NAME[] = "std_msgs/msg/Header";

// Define type names, field names, and default values
static char armor_msgs__msg__ArmorDetection__FIELD_NAME__header[] = "header";
static char armor_msgs__msg__ArmorDetection__FIELD_NAME__armors[] = "armors";

static rosidl_runtime_c__type_description__Field armor_msgs__msg__ArmorDetection__FIELDS[] = {
  {
    {armor_msgs__msg__ArmorDetection__FIELD_NAME__header, 6, 6},
    {
      rosidl_runtime_c__type_description__FieldType__FIELD_TYPE_NESTED_TYPE,
      0,
      0,
      {std_msgs__msg__Header__TYPE_NAME, 19, 19},
    },
    {NULL, 0, 0},
  },
  {
    {armor_msgs__msg__ArmorDetection__FIELD_NAME__armors, 6, 6},
    {
      rosidl_runtime_c__type_description__FieldType__FIELD_TYPE_NESTED_TYPE_UNBOUNDED_SEQUENCE,
      0,
      0,
      {armor_msgs__msg__Armor__TYPE_NAME, 20, 20},
    },
    {NULL, 0, 0},
  },
};

static rosidl_runtime_c__type_description__IndividualTypeDescription armor_msgs__msg__ArmorDetection__REFERENCED_TYPE_DESCRIPTIONS[] = {
  {
    {armor_msgs__msg__Armor__TYPE_NAME, 20, 20},
    {NULL, 0, 0},
  },
  {
    {builtin_interfaces__msg__Time__TYPE_NAME, 27, 27},
    {NULL, 0, 0},
  },
  {
    {geometry_msgs__msg__Point32__TYPE_NAME, 25, 25},
    {NULL, 0, 0},
  },
  {
    {std_msgs__msg__Header__TYPE_NAME, 19, 19},
    {NULL, 0, 0},
  },
};

const rosidl_runtime_c__type_description__TypeDescription *
armor_msgs__msg__ArmorDetection__get_type_description(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static bool constructed = false;
  static const rosidl_runtime_c__type_description__TypeDescription description = {
    {
      {armor_msgs__msg__ArmorDetection__TYPE_NAME, 29, 29},
      {armor_msgs__msg__ArmorDetection__FIELDS, 2, 2},
    },
    {armor_msgs__msg__ArmorDetection__REFERENCED_TYPE_DESCRIPTIONS, 4, 4},
  };
  if (!constructed) {
    assert(0 == memcmp(&armor_msgs__msg__Armor__EXPECTED_HASH, armor_msgs__msg__Armor__get_type_hash(NULL), sizeof(rosidl_type_hash_t)));
    description.referenced_type_descriptions.data[0].fields = armor_msgs__msg__Armor__get_type_description(NULL)->type_description.fields;
    assert(0 == memcmp(&builtin_interfaces__msg__Time__EXPECTED_HASH, builtin_interfaces__msg__Time__get_type_hash(NULL), sizeof(rosidl_type_hash_t)));
    description.referenced_type_descriptions.data[1].fields = builtin_interfaces__msg__Time__get_type_description(NULL)->type_description.fields;
    assert(0 == memcmp(&geometry_msgs__msg__Point32__EXPECTED_HASH, geometry_msgs__msg__Point32__get_type_hash(NULL), sizeof(rosidl_type_hash_t)));
    description.referenced_type_descriptions.data[2].fields = geometry_msgs__msg__Point32__get_type_description(NULL)->type_description.fields;
    assert(0 == memcmp(&std_msgs__msg__Header__EXPECTED_HASH, std_msgs__msg__Header__get_type_hash(NULL), sizeof(rosidl_type_hash_t)));
    description.referenced_type_descriptions.data[3].fields = std_msgs__msg__Header__get_type_description(NULL)->type_description.fields;
    constructed = true;
  }
  return &description;
}

static char toplevel_type_raw_source[] =
  "# \\xe4\\xb8\\x80\\xe5\\xb8\\xa7\\xe4\\xb8\\x80\\xe6\\x9d\\xa1\\xe6\\xa3\\x80\\xe6\\xb5\\x8b\\xe6\\xb6\\x88\\xe6\\x81\\xaf\\xef\\xbc\\x88\\xe5\\xaf\\xb9\\xe5\\xba\\x94\\xe8\\xaf\\xbe\\xe7\\xa8\\x8b\\xe7\\xac\\xac 6.2 \\xe8\\x8a\\x82\\xe5\\x8f\\x82\\xe8\\x80\\x83\\xe8\\xae\\xbe\\xe8\\xae\\xa1\\xef\\xbc\\x89\n"
  "std_msgs/Header header   # \\xe5\\xa5\\x91\\xe7\\xba\\xa6A\\xef\\xbc\\x9a\\xe7\\x9b\\xb4\\xe6\\x8e\\xa5\\xe9\\x80\\x8f\\xe4\\xbc\\xa0\\xe8\\xbe\\x93\\xe5\\x85\\xa5\\xe5\\x9b\\xbe\\xe5\\x83\\x8f header\\xef\\xbc\\x88\\xe6\\x97\\xb6\\xe9\\x97\\xb4\\xe6\\x88\\xb3 + frame_id\\xef\\xbc\\x89\n"
  "Armor[] armors           # \\xe5\\xa5\\x91\\xe7\\xba\\xa6C\\xef\\xbc\\x9a\\xe6\\x9c\\xac\\xe5\\xb8\\xa7\\xe6\\xa3\\x80\\xe5\\x87\\xba\\xe7\\x9a\\x84\\xe5\\xae\\x9e\\xe4\\xbe\\x8b\\xe5\\x88\\x97\\xe8\\xa1\\xa8\\xef\\xbc\\x9b\\xe6\\x9c\\x89\\xe6\\x95\\x88\\xe5\\xb8\\xa7\\xe6\\x97\\xa0\\xe7\\x9b\\xae\\xe6\\xa0\\x87\\xe6\\x97\\xb6\\xe4\\xb8\\xba\\xe7\\xa9\\xba\\xe6\\x95\\xb0\\xe7\\xbb\\x84\\xef\\xbc\\x88\\xe4\\xb8\\x8d\\xe5\\xa1\\xab 0 \\xe5\\x8d\\xa0\\xe4\\xbd\\x8d\\xef\\xbc\\x89\n"
  "                         # \\xe5\\xae\\x9e\\xe4\\xbe\\x8b\\xe4\\xb9\\x8b\\xe9\\x97\\xb4\\xe6\\x97\\xa0\\xe5\\x85\\x88\\xe5\\x90\\x8e\\xef\\xbc\\x9b\\xe5\\xae\\x9e\\xe4\\xbe\\x8b\\xe5\\x86\\x85\\xe9\\x83\\xa8 0~3 \\xe9\\xa1\\xba\\xe5\\xba\\x8f\\xe5\\x9b\\xba\\xe5\\xae\\x9a\\xef\\xbc\\x88\\xe5\\xa5\\x91\\xe7\\xba\\xa6B\\xef\\xbc\\x8c\\xe8\\xa7\\x81 Armor.msg\\xef\\xbc\\x89";

static char msg_encoding[] = "msg";

// Define all individual source functions

const rosidl_runtime_c__type_description__TypeSource *
armor_msgs__msg__ArmorDetection__get_individual_type_description_source(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static const rosidl_runtime_c__type_description__TypeSource source = {
    {armor_msgs__msg__ArmorDetection__TYPE_NAME, 29, 29},
    {msg_encoding, 3, 3},
    {toplevel_type_raw_source, 219, 219},
  };
  return &source;
}

const rosidl_runtime_c__type_description__TypeSource__Sequence *
armor_msgs__msg__ArmorDetection__get_type_description_sources(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static rosidl_runtime_c__type_description__TypeSource sources[5];
  static const rosidl_runtime_c__type_description__TypeSource__Sequence source_sequence = {sources, 5, 5};
  static bool constructed = false;
  if (!constructed) {
    sources[0] = *armor_msgs__msg__ArmorDetection__get_individual_type_description_source(NULL),
    sources[1] = *armor_msgs__msg__Armor__get_individual_type_description_source(NULL);
    sources[2] = *builtin_interfaces__msg__Time__get_individual_type_description_source(NULL);
    sources[3] = *geometry_msgs__msg__Point32__get_individual_type_description_source(NULL);
    sources[4] = *std_msgs__msg__Header__get_individual_type_description_source(NULL);
    constructed = true;
  }
  return &source_sequence;
}
