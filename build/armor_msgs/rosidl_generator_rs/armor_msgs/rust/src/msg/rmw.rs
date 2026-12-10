#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};


#[link(name = "armor_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__armor_msgs__msg__Armor() -> *const std::ffi::c_void;
}

#[link(name = "armor_msgs__rosidl_generator_c")]
extern "C" {
    fn armor_msgs__msg__Armor__init(msg: *mut Armor) -> bool;
    fn armor_msgs__msg__Armor__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<Armor>, size: usize) -> bool;
    fn armor_msgs__msg__Armor__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<Armor>);
    fn armor_msgs__msg__Armor__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<Armor>, out_seq: *mut rosidl_runtime_rs::Sequence<Armor>) -> bool;
}

// Corresponds to armor_msgs__msg__Armor
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// 单个装甲板实例（对应课程第 6.2 节参考设计）

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct Armor {
    /// 目标颜色：RED 或 BLUE
    pub color: u8,

    /// 四点定长有序（0~3）；原图像素浮点坐标；z 填 0
    /// 顺序语义：0=左灯条上端 1=右灯条上端 2=右灯条下端 3=左灯条下端
    pub corners: [geometry_msgs::msg::rmw::Point32; 4],

}

impl Armor {

    // This constant is not documented.
    #[allow(missing_docs)]
    pub const RED: u8 = 0;


    // This constant is not documented.
    #[allow(missing_docs)]
    pub const BLUE: u8 = 1;

}


impl Default for Armor {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !armor_msgs__msg__Armor__init(&mut msg as *mut _) {
        panic!("Call to armor_msgs__msg__Armor__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for Armor {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { armor_msgs__msg__Armor__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { armor_msgs__msg__Armor__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { armor_msgs__msg__Armor__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for Armor {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for Armor where Self: Sized {
  const TYPE_NAME: &'static str = "armor_msgs/msg/Armor";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__armor_msgs__msg__Armor() }
  }
}


#[link(name = "armor_msgs__rosidl_typesupport_c")]
extern "C" {
    fn rosidl_typesupport_c__get_message_type_support_handle__armor_msgs__msg__ArmorDetection() -> *const std::ffi::c_void;
}

#[link(name = "armor_msgs__rosidl_generator_c")]
extern "C" {
    fn armor_msgs__msg__ArmorDetection__init(msg: *mut ArmorDetection) -> bool;
    fn armor_msgs__msg__ArmorDetection__Sequence__init(seq: *mut rosidl_runtime_rs::Sequence<ArmorDetection>, size: usize) -> bool;
    fn armor_msgs__msg__ArmorDetection__Sequence__fini(seq: *mut rosidl_runtime_rs::Sequence<ArmorDetection>);
    fn armor_msgs__msg__ArmorDetection__Sequence__copy(in_seq: &rosidl_runtime_rs::Sequence<ArmorDetection>, out_seq: *mut rosidl_runtime_rs::Sequence<ArmorDetection>) -> bool;
}

// Corresponds to armor_msgs__msg__ArmorDetection
#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]

/// 一帧一条检测消息（对应课程第 6.2 节参考设计）

#[repr(C)]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ArmorDetection {
    /// 契约A：直接透传输入图像 header（时间戳 + frame_id）
    pub header: std_msgs::msg::rmw::Header,

    /// 契约C：本帧检出的实例列表；有效帧无目标时为空数组（不填 0 占位）
    /// 实例之间无先后；实例内部 0~3 顺序固定（契约B，见 Armor.msg）
    pub armors: rosidl_runtime_rs::Sequence<super::super::msg::rmw::Armor>,

}



impl Default for ArmorDetection {
  fn default() -> Self {
    unsafe {
      let mut msg = std::mem::zeroed();
      if !armor_msgs__msg__ArmorDetection__init(&mut msg as *mut _) {
        panic!("Call to armor_msgs__msg__ArmorDetection__init() failed");
      }
      msg
    }
  }
}

impl rosidl_runtime_rs::SequenceAlloc for ArmorDetection {
  fn sequence_init(seq: &mut rosidl_runtime_rs::Sequence<Self>, size: usize) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { armor_msgs__msg__ArmorDetection__Sequence__init(seq as *mut _, size) }
  }
  fn sequence_fini(seq: &mut rosidl_runtime_rs::Sequence<Self>) {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { armor_msgs__msg__ArmorDetection__Sequence__fini(seq as *mut _) }
  }
  fn sequence_copy(in_seq: &rosidl_runtime_rs::Sequence<Self>, out_seq: &mut rosidl_runtime_rs::Sequence<Self>) -> bool {
    // SAFETY: This is safe since the pointer is guaranteed to be valid/initialized.
    unsafe { armor_msgs__msg__ArmorDetection__Sequence__copy(in_seq, out_seq as *mut _) }
  }
}

impl rosidl_runtime_rs::Message for ArmorDetection {
  type RmwMsg = Self;
  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> { msg_cow }
  fn from_rmw_message(msg: Self::RmwMsg) -> Self { msg }
}

impl rosidl_runtime_rs::RmwMessage for ArmorDetection where Self: Sized {
  const TYPE_NAME: &'static str = "armor_msgs/msg/ArmorDetection";
  fn get_type_support() -> *const std::ffi::c_void {
    // SAFETY: No preconditions for this function.
    unsafe { rosidl_typesupport_c__get_message_type_support_handle__armor_msgs__msg__ArmorDetection() }
  }
}


