#[cfg(feature = "serde")]
use serde::{Deserialize, Serialize};



// Corresponds to armor_msgs__msg__Armor
/// 单个装甲板实例（对应课程第 6.2 节参考设计）

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct Armor {
    /// 目标颜色：RED 或 BLUE
    pub color: u8,

    /// 四点定长有序（0~3）；原图像素浮点坐标；z 填 0
    /// 顺序语义：0=左灯条上端 1=右灯条上端 2=右灯条下端 3=左灯条下端
    pub corners: [geometry_msgs::msg::Point32; 4],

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
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::Armor::default())
  }
}

impl rosidl_runtime_rs::Message for Armor {
  type RmwMsg = super::msg::rmw::Armor;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        color: msg.color,
        corners: msg.corners
          .map(|elem| geometry_msgs::msg::Point32::into_rmw_message(std::borrow::Cow::Owned(elem)).into_owned()),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
      color: msg.color,
        corners: msg.corners
          .iter()
          .map(|elem| geometry_msgs::msg::Point32::into_rmw_message(std::borrow::Cow::Borrowed(elem)).into_owned())
          .collect::<Vec<_>>()
          .try_into()
          .unwrap(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      color: msg.color,
      corners: msg.corners
        .map(geometry_msgs::msg::Point32::from_rmw_message),
    }
  }
}


// Corresponds to armor_msgs__msg__ArmorDetection
/// 一帧一条检测消息（对应课程第 6.2 节参考设计）

#[cfg_attr(feature = "serde", derive(Deserialize, Serialize))]
#[derive(Clone, Debug, PartialEq, PartialOrd)]
pub struct ArmorDetection {
    /// 契约A：直接透传输入图像 header（时间戳 + frame_id）
    pub header: std_msgs::msg::Header,

    /// 契约C：本帧检出的实例列表；有效帧无目标时为空数组（不填 0 占位）
    /// 实例之间无先后；实例内部 0~3 顺序固定（契约B，见 Armor.msg）
    pub armors: Vec<super::msg::Armor>,

}



impl Default for ArmorDetection {
  fn default() -> Self {
    <Self as rosidl_runtime_rs::Message>::from_rmw_message(super::msg::rmw::ArmorDetection::default())
  }
}

impl rosidl_runtime_rs::Message for ArmorDetection {
  type RmwMsg = super::msg::rmw::ArmorDetection;

  fn into_rmw_message(msg_cow: std::borrow::Cow<'_, Self>) -> std::borrow::Cow<'_, Self::RmwMsg> {
    match msg_cow {
      std::borrow::Cow::Owned(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Owned(msg.header)).into_owned(),
        armors: msg.armors
          .into_iter()
          .map(|elem| super::msg::Armor::into_rmw_message(std::borrow::Cow::Owned(elem)).into_owned())
          .collect(),
      }),
      std::borrow::Cow::Borrowed(msg) => std::borrow::Cow::Owned(Self::RmwMsg {
        header: std_msgs::msg::Header::into_rmw_message(std::borrow::Cow::Borrowed(&msg.header)).into_owned(),
        armors: msg.armors
          .iter()
          .map(|elem| super::msg::Armor::into_rmw_message(std::borrow::Cow::Borrowed(elem)).into_owned())
          .collect(),
      })
    }
  }

  fn from_rmw_message(msg: Self::RmwMsg) -> Self {
    Self {
      header: std_msgs::msg::Header::from_rmw_message(msg.header),
      armors: msg.armors
          .into_iter()
          .map(super::msg::Armor::from_rmw_message)
          .collect(),
    }
  }
}


