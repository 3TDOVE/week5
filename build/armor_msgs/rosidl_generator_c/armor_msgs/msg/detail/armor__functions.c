// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from armor_msgs:msg/Armor.idl
// generated code does not contain a copyright notice
#include "armor_msgs/msg/detail/armor__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


// Include directives for member types
// Member `corners`
#include "geometry_msgs/msg/detail/point32__functions.h"

bool
armor_msgs__msg__Armor__init(armor_msgs__msg__Armor * msg)
{
  if (!msg) {
    return false;
  }
  // color
  // corners
  for (size_t i = 0; i < 4; ++i) {
    if (!geometry_msgs__msg__Point32__init(&msg->corners[i])) {
      armor_msgs__msg__Armor__fini(msg);
      return false;
    }
  }
  return true;
}

void
armor_msgs__msg__Armor__fini(armor_msgs__msg__Armor * msg)
{
  if (!msg) {
    return;
  }
  // color
  // corners
  for (size_t i = 0; i < 4; ++i) {
    geometry_msgs__msg__Point32__fini(&msg->corners[i]);
  }
}

bool
armor_msgs__msg__Armor__are_equal(const armor_msgs__msg__Armor * lhs, const armor_msgs__msg__Armor * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // color
  if (lhs->color != rhs->color) {
    return false;
  }
  // corners
  for (size_t i = 0; i < 4; ++i) {
    if (!geometry_msgs__msg__Point32__are_equal(
        &(lhs->corners[i]), &(rhs->corners[i])))
    {
      return false;
    }
  }
  return true;
}

bool
armor_msgs__msg__Armor__copy(
  const armor_msgs__msg__Armor * input,
  armor_msgs__msg__Armor * output)
{
  if (!input || !output) {
    return false;
  }
  // color
  output->color = input->color;
  // corners
  for (size_t i = 0; i < 4; ++i) {
    if (!geometry_msgs__msg__Point32__copy(
        &(input->corners[i]), &(output->corners[i])))
    {
      return false;
    }
  }
  return true;
}

armor_msgs__msg__Armor *
armor_msgs__msg__Armor__create(void)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  armor_msgs__msg__Armor * msg = (armor_msgs__msg__Armor *)allocator.allocate(sizeof(armor_msgs__msg__Armor), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(armor_msgs__msg__Armor));
  bool success = armor_msgs__msg__Armor__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
armor_msgs__msg__Armor__destroy(armor_msgs__msg__Armor * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    armor_msgs__msg__Armor__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
armor_msgs__msg__Armor__Sequence__init(armor_msgs__msg__Armor__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  armor_msgs__msg__Armor * data = NULL;

  if (size) {
    if (size > SIZE_MAX / sizeof(armor_msgs__msg__Armor)) {
      return false;
    }
    data = (armor_msgs__msg__Armor *)allocator.zero_allocate(size, sizeof(armor_msgs__msg__Armor), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = armor_msgs__msg__Armor__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        armor_msgs__msg__Armor__fini(&data[i - 1]);
      }
      allocator.deallocate(data, allocator.state);
      return false;
    }
  }
  array->data = data;
  array->size = size;
  array->capacity = size;
  return true;
}

void
armor_msgs__msg__Armor__Sequence__fini(armor_msgs__msg__Armor__Sequence * array)
{
  if (!array) {
    return;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();

  if (array->data) {
    // ensure that data and capacity values are consistent
    assert(array->capacity > 0);
    // finalize all array elements
    for (size_t i = 0; i < array->capacity; ++i) {
      armor_msgs__msg__Armor__fini(&array->data[i]);
    }
    allocator.deallocate(array->data, allocator.state);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
  } else {
    // ensure that data, size, and capacity values are consistent
    assert(0 == array->size);
    assert(0 == array->capacity);
  }
}

armor_msgs__msg__Armor__Sequence *
armor_msgs__msg__Armor__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  armor_msgs__msg__Armor__Sequence * array = (armor_msgs__msg__Armor__Sequence *)allocator.allocate(sizeof(armor_msgs__msg__Armor__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = armor_msgs__msg__Armor__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
armor_msgs__msg__Armor__Sequence__destroy(armor_msgs__msg__Armor__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    armor_msgs__msg__Armor__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
armor_msgs__msg__Armor__Sequence__are_equal(const armor_msgs__msg__Armor__Sequence * lhs, const armor_msgs__msg__Armor__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!armor_msgs__msg__Armor__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
armor_msgs__msg__Armor__Sequence__copy(
  const armor_msgs__msg__Armor__Sequence * input,
  armor_msgs__msg__Armor__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    if (input->size > SIZE_MAX / sizeof(armor_msgs__msg__Armor)) {
      return false;
    }
    const size_t allocation_size =
      input->size * sizeof(armor_msgs__msg__Armor);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    armor_msgs__msg__Armor * data =
      (armor_msgs__msg__Armor *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!armor_msgs__msg__Armor__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          armor_msgs__msg__Armor__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!armor_msgs__msg__Armor__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
