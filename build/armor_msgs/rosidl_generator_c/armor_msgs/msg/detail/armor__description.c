// generated from rosidl_generator_c/resource/idl__description.c.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice

#include "armor_msgs/msg/detail/armor__functions.h"

ROSIDL_GENERATOR_C_PUBLIC_armor_msgs
const rosidl_type_hash_t *
armor_msgs__msg__Armor__get_type_hash(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static rosidl_type_hash_t hash = {1, {
      0x67, 0x47, 0x22, 0xf4, 0x21, 0x58, 0x32, 0xec,
      0xe5, 0x92, 0xb7, 0xd0, 0x40, 0x61, 0xea, 0x3f,
      0xf0, 0x0f, 0xf3, 0xa8, 0x0c, 0x6e, 0x61, 0xa9,
      0x53, 0x73, 0xf7, 0x76, 0xc2, 0x2c, 0x3a, 0x3a,
    }};
  return &hash;
}

#include <assert.h>
#include <string.h>

// Include directives for referenced types
#include "geometry_msgs/msg/detail/point32__functions.h"

// Hashes for external referenced types
#ifndef NDEBUG
static const rosidl_type_hash_t geometry_msgs__msg__Point32__EXPECTED_HASH = {1, {
    0x2f, 0xc4, 0xdb, 0x7c, 0xae, 0x16, 0xa4, 0x58,
    0x2c, 0x79, 0xa5, 0x6b, 0x66, 0x17, 0x3a, 0x8d,
    0x48, 0xd5, 0x2c, 0x7d, 0xc5, 0x20, 0xdd, 0xc5,
    0x5a, 0x0d, 0x4b, 0xcf, 0x2a, 0x4b, 0xfd, 0xbc,
  }};
#endif

static char armor_msgs__msg__Armor__TYPE_NAME[] = "armor_msgs/msg/Armor";
static char geometry_msgs__msg__Point32__TYPE_NAME[] = "geometry_msgs/msg/Point32";

// Define type names, field names, and default values
static char armor_msgs__msg__Armor__FIELD_NAME__color[] = "color";
static char armor_msgs__msg__Armor__FIELD_NAME__corners[] = "corners";

static rosidl_runtime_c__type_description__Field armor_msgs__msg__Armor__FIELDS[] = {
  {
    {armor_msgs__msg__Armor__FIELD_NAME__color, 5, 5},
    {
      rosidl_runtime_c__type_description__FieldType__FIELD_TYPE_UINT8,
      0,
      0,
      {NULL, 0, 0},
    },
    {NULL, 0, 0},
  },
  {
    {armor_msgs__msg__Armor__FIELD_NAME__corners, 7, 7},
    {
      rosidl_runtime_c__type_description__FieldType__FIELD_TYPE_NESTED_TYPE_ARRAY,
      4,
      0,
      {geometry_msgs__msg__Point32__TYPE_NAME, 25, 25},
    },
    {NULL, 0, 0},
  },
};

static rosidl_runtime_c__type_description__IndividualTypeDescription armor_msgs__msg__Armor__REFERENCED_TYPE_DESCRIPTIONS[] = {
  {
    {geometry_msgs__msg__Point32__TYPE_NAME, 25, 25},
    {NULL, 0, 0},
  },
};

const rosidl_runtime_c__type_description__TypeDescription *
armor_msgs__msg__Armor__get_type_description(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static bool constructed = false;
  static const rosidl_runtime_c__type_description__TypeDescription description = {
    {
      {armor_msgs__msg__Armor__TYPE_NAME, 20, 20},
      {armor_msgs__msg__Armor__FIELDS, 2, 2},
    },
    {armor_msgs__msg__Armor__REFERENCED_TYPE_DESCRIPTIONS, 1, 1},
  };
  if (!constructed) {
    assert(0 == memcmp(&geometry_msgs__msg__Point32__EXPECTED_HASH, geometry_msgs__msg__Point32__get_type_hash(NULL), sizeof(rosidl_type_hash_t)));
    description.referenced_type_descriptions.data[0].fields = geometry_msgs__msg__Point32__get_type_description(NULL)->type_description.fields;
    constructed = true;
  }
  return &description;
}

static char toplevel_type_raw_source[] =
  "# \\xe5\\x8d\\x95\\xe4\\xb8\\xaa\\xe8\\xa3\\x85\\xe7\\x94\\xb2\\xe6\\x9d\\xbf\\xe5\\xae\\x9e\\xe4\\xbe\\x8b\\xef\\xbc\\x88\\xe5\\xaf\\xb9\\xe5\\xba\\x94\\xe8\\xaf\\xbe\\xe7\\xa8\\x8b\\xe7\\xac\\xac 6.2 \\xe8\\x8a\\x82\\xe5\\x8f\\x82\\xe8\\x80\\x83\\xe8\\xae\\xbe\\xe8\\xae\\xa1\\xef\\xbc\\x89\n"
  "uint8 RED=0\n"
  "uint8 BLUE=1\n"
  "uint8 color                   # \\xe7\\x9b\\xae\\xe6\\xa0\\x87\\xe9\\xa2\\x9c\\xe8\\x89\\xb2\\xef\\xbc\\x9aRED \\xe6\\x88\\x96 BLUE\n"
  "geometry_msgs/Point32[4] corners  # \\xe5\\x9b\\x9b\\xe7\\x82\\xb9\\xe5\\xae\\x9a\\xe9\\x95\\xbf\\xe6\\x9c\\x89\\xe5\\xba\\x8f\\xef\\xbc\\x880~3\\xef\\xbc\\x89\\xef\\xbc\\x9b\\xe5\\x8e\\x9f\\xe5\\x9b\\xbe\\xe5\\x83\\x8f\\xe7\\xb4\\xa0\\xe6\\xb5\\xae\\xe7\\x82\\xb9\\xe5\\x9d\\x90\\xe6\\xa0\\x87\\xef\\xbc\\x9bz \\xe5\\xa1\\xab 0\n"
  "                                 # \\xe9\\xa1\\xba\\xe5\\xba\\x8f\\xe8\\xaf\\xad\\xe4\\xb9\\x89\\xef\\xbc\\x9a0=\\xe5\\xb7\\xa6\\xe7\\x81\\xaf\\xe6\\x9d\\xa1\\xe4\\xb8\\x8a\\xe7\\xab\\xaf 1=\\xe5\\x8f\\xb3\\xe7\\x81\\xaf\\xe6\\x9d\\xa1\\xe4\\xb8\\x8a\\xe7\\xab\\xaf 2=\\xe5\\x8f\\xb3\\xe7\\x81\\xaf\\xe6\\x9d\\xa1\\xe4\\xb8\\x8b\\xe7\\xab\\xaf 3=\\xe5\\xb7\\xa6\\xe7\\x81\\xaf\\xe6\\x9d\\xa1\\xe4\\xb8\\x8b\\xe7\\xab\\xaf";

static char msg_encoding[] = "msg";

// Define all individual source functions

const rosidl_runtime_c__type_description__TypeSource *
armor_msgs__msg__Armor__get_individual_type_description_source(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static const rosidl_runtime_c__type_description__TypeSource source = {
    {armor_msgs__msg__Armor__TYPE_NAME, 20, 20},
    {msg_encoding, 3, 3},
    {toplevel_type_raw_source, 235, 235},
  };
  return &source;
}

const rosidl_runtime_c__type_description__TypeSource__Sequence *
armor_msgs__msg__Armor__get_type_description_sources(
  const rosidl_message_type_support_t * type_support)
{
  (void)type_support;
  static rosidl_runtime_c__type_description__TypeSource sources[2];
  static const rosidl_runtime_c__type_description__TypeSource__Sequence source_sequence = {sources, 2, 2};
  static bool constructed = false;
  if (!constructed) {
    sources[0] = *armor_msgs__msg__Armor__get_individual_type_description_source(NULL),
    sources[1] = *geometry_msgs__msg__Point32__get_individual_type_description_source(NULL);
    constructed = true;
  }
  return &source_sequence;
}
