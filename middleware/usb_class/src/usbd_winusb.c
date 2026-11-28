/*!
 * @file    usbd_winusb.c
 * @brief   WinUSB 自定义设备类源文件
 * @details 基于官方 CDC 例程魔改，实现免驱 WinUSB 数据传输。
 *
 * @author  胡泽斐
 * @version V0.1.0
 * @date    2026-11-28
 */

#include "usbd_winusb.h"

#define USBD_VID            0x5555U
#define USBD_PID            0x5710U

/* ========================================================================
 * 1. 微软 OS 描述符 (从旧工程原封不动提取，用于 WinUSB 免驱)
 * ======================================================================== */
#define USB_LEN_OS_DESC                 0x12U
#define USB_LEN_EXT_PROPERTIES_DESC     0x8EU
#define USB_LEN_COMPAT_ID_DESC          0x28U

/* 特征字符串描述符，包含 "MSFT100" 和 Vendor Code (0x01) */
static const uint8_t USBD_OSStrDesc[USB_LEN_OS_DESC] = {
    0x12, 0x03, 0x4D, 0x00, 0x53, 0x00, 0x46, 0x00, 0x54, 0x00,
    0x31, 0x00, 0x30, 0x00, 0x30, 0x00, 0x01, 0x00
};

/* 扩展属性描述符，包含设备接口 GUID */
static const uint8_t USBD_ExtPropertiesDesc[USB_LEN_EXT_PROPERTIES_DESC] = {
    0x8E, 0x00, 0x00, 0x00, 0x00, 0x01, 0x04, 0x00, 0x01, 0x00,
    0x84, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x28, 0x00,
    'D', 0x00, 'e', 0x00, 'v', 0x00, 'i', 0x00, 'c', 0x00, 'e', 0x00,
    'I', 0x00, 'n', 0x00, 't', 0x00, 'e', 0x00, 'r', 0x00, 'f', 0x00,
    'a', 0x00, 'c', 0x00, 'e', 0x00, 'G', 0x00, 'U', 0x00, 'I', 0x00,
    'D', 0x00, 0x00, 0x00, 0x4E, 0x00, 0x00, 0x00,
    '{', 0x00, '1', 0x00, '2', 0x00, '3', 0x00, '4', 0x00, '5', 0x00, '6', 0x00, '7', 0x00, '8', 0x00,
    '-', 0x00, '1', 0x00, '2', 0x00, '3', 0x00, '4', 0x00,
    '-', 0x00, '1', 0x00, '2', 0x00, '3', 0x00, '4', 0x00,
    '-', 0x00, '1', 0x00, '2', 0x00, '3', 0x00, '4', 0x00,
    '-', 0x00, '1', 0x00, '2', 0x00, '3', 0x00, '4', 0x00, '5', 0x00, '6', 0x00, '7', 0x00, '8', 0x00, '9', 0x00, 'A', 0x00, 'B', 0x00, 'C', 0x00,
    '}', 0x00, 0x00, 0x00
};

/* 兼容 ID 描述符 */
static const uint8_t USBD_CompatIDDesc[USB_LEN_COMPAT_ID_DESC] = {
    0x28, 0x00, 0x00, 0x00, 0x00, 0x01, 0x05, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 'W', 'I', 'N', 'U', 'S', 'B', 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* ========================================================================
 * 2. 标准 USB 描述符
 * ======================================================================== */
/* 设备描述符 */
const usb_desc_dev winusb_dev_desc = {
    .header = { .bLength = USB_DEV_DESC_LEN, .bDescriptorType = USB_DESCTYPE_DEV },
    .bcdUSB                = 0x0200U,
    .bDeviceClass          = 0x00U,           /* 接口中定义类 */
    .bDeviceSubClass       = 0x00U,
    .bDeviceProtocol       = 0x00U,
    .bMaxPacketSize0       = USB_FS_EP0_MAX_LEN,
    .idVendor              = USBD_VID,
    .idProduct             = USBD_PID,
    .bcdDevice             = 0x0100U,
    .iManufacturer         = STR_IDX_MFC,
    .iProduct              = STR_IDX_PRODUCT,
    .iSerialNumber         = STR_IDX_SERIAL,
    .bNumberConfigurations = USBD_CFG_MAX_NUM
};

/* 配置描述符集合 (必须紧凑排列) */
#pragma pack(1)
typedef struct {
    usb_desc_config         config;
    usb_desc_itf            itf;
    usb_desc_ep             ep_out;
    usb_desc_ep             ep_in;
} winusb_config_desc_set;
#pragma pack()

const winusb_config_desc_set winusb_config_desc = {
    .config = {
        .header = { .bLength = sizeof(usb_desc_config), .bDescriptorType = USB_DESCTYPE_CONFIG },
        .wTotalLength         = sizeof(winusb_config_desc_set),
        .bNumInterfaces       = 0x01U,
        .bConfigurationValue  = 0x01U,
        .iConfiguration       = 0x00U,
        .bmAttributes         = 0x80U,
        .bMaxPower            = 0x32U
    },
    .itf = {
        .header = { .bLength = sizeof(usb_desc_itf), .bDescriptorType = USB_DESCTYPE_ITF },
        .bInterfaceNumber     = 0x00U,
        .bAlternateSetting    = 0x00U,
        .bNumEndpoints        = 0x02U,
        .bInterfaceClass      = 0xFFU,        /* 厂商自定义类 */
        .bInterfaceSubClass   = 0x00U,
        .bInterfaceProtocol   = 0x00U,
        .iInterface           = 0x00U
    },
    .ep_out = {
        .header = { .bLength = sizeof(usb_desc_ep), .bDescriptorType = USB_DESCTYPE_EP },
        .bEndpointAddress     = CUSTOM_OUT_EP, /* 0x01 */
        .bmAttributes         = USB_EP_ATTR_BULK,
        .wMaxPacketSize       = USB_CUSTOM_DATA_PACKET_SIZE,
        .bInterval            = 0x00U
    },
    .ep_in = {
        .header = { .bLength = sizeof(usb_desc_ep), .bDescriptorType = USB_DESCTYPE_EP },
        .bEndpointAddress     = CUSTOM_IN_EP,  /* 0x83 */
        .bmAttributes         = USB_EP_ATTR_BULK,
        .wMaxPacketSize       = USB_CUSTOM_DATA_PACKET_SIZE,
        .bInterval            = 0x00U
    }
};

/* 字符串描述符 */
static const usb_desc_LANGID usbd_language_id_desc = {
    .header = { .bLength = sizeof(usb_desc_LANGID), .bDescriptorType = USB_DESCTYPE_STR },
    .wLANGID = ENG_LANGID
};

static const usb_desc_str manufacturer_string = {
    .header = { .bLength = USB_STRING_LEN(10U), .bDescriptorType = USB_DESCTYPE_STR },
    .unicode_string = {'G', 'i', 'g', 'a', 'D', 'e', 'v', 'i', 'c', 'e'}
};

static const usb_desc_str product_string = {
    .header = { .bLength = USB_STRING_LEN(12U), .bDescriptorType = USB_DESCTYPE_STR },
    .unicode_string = {'U', 'S', 'B', '-', 'T', 'O', '-', 'C', 'A', 'N', ' ', ' '}
};

static usb_desc_str serial_string = {
    .header = { .bLength = USB_STRING_LEN(12U), .bDescriptorType = USB_DESCTYPE_STR }
};

void *const usbd_winusb_strings[] = {
    [STR_IDX_LANGID]  = (uint8_t *)&usbd_language_id_desc,
    [STR_IDX_MFC]     = (uint8_t *)&manufacturer_string,
    [STR_IDX_PRODUCT] = (uint8_t *)&product_string,
    [STR_IDX_SERIAL]  = (uint8_t *)&serial_string
};

usb_desc winusb_desc = {
    .dev_desc    = (uint8_t *)&winusb_dev_desc,
    .config_desc = (uint8_t *)&winusb_config_desc,
    .strings     = usbd_winusb_strings
};

/* ========================================================================
 * 3. 类回调函数实现
 * ======================================================================== */
static uint8_t winusb_init(usb_dev *udev, uint8_t config_index);
static uint8_t winusb_deinit(usb_dev *udev, uint8_t config_index);
static uint8_t winusb_req(usb_dev *udev, usb_req *req);
static uint8_t winusb_in(usb_dev *udev, uint8_t ep_num);
static uint8_t winusb_out(usb_dev *udev, uint8_t ep_num);

/* WinUSB 类回调结构体 */
usb_class_core winusb_class = {
    .command   = NO_CMD,
    .alter_set = 0U,
    .init      = winusb_init,
    .deinit    = winusb_deinit,
    .req_proc  = winusb_req,
    .ctlx_out  = NULL,  /* WinUSB 不使用控制端点接收数据 */
    .data_in   = winusb_in,
    .data_out  = winusb_out
};

/*!
 * @brief      处理非标准请求 (包含 WinUSB 免驱核心魔法)
 * @param[in]  udev: USB 设备句柄
 * @param[in]  req: USB 请求结构体
 * @return     USBD_OK
 */
static uint8_t winusb_req(usb_dev *udev, usb_req *req)
{
    usb_transc *transc = &udev->dev.transc_in[0];

    /* 1. 拦截 GET_DESCRIPTOR (字符串) 且 wIndex 为 0xEE */
    if ((USB_GET_DESCRIPTOR == req->bRequest) && (0x03U == (req->wValue >> 8)) && (0xEEU == req->wIndex)) {
        transc->xfer_buf = (uint8_t *)USBD_OSStrDesc;
        transc->remain_len = USB_LEN_OS_DESC;
        return USBD_OK;
    }

    /* 2. 处理厂商自定义请求 (Vendor Code 为 0x01) */
    if (0x01U == req->bRequest) {
        switch (req->wIndex) {
            case 0x04U: /* 扩展属性描述符 (GUID) */
                transc->xfer_buf = (uint8_t *)USBD_ExtPropertiesDesc;
                transc->remain_len = USB_LEN_EXT_PROPERTIES_DESC;
                break;
            case 0x05U: /* 兼容 ID 描述符 */
                transc->xfer_buf = (uint8_t *)USBD_CompatIDDesc;
                transc->remain_len = USB_LEN_COMPAT_ID_DESC;
                break;
            default:
                break;
        }
        return USBD_OK;
    }

    return USBD_OK;
}

/*!
 * @brief      初始化 WinUSB 类 (配置端点)
 * @param[in]  udev: USB 设备句柄
 * @param[in]  config_index: 配置索引
 * @return     USBD_OK
 */
static uint8_t winusb_init(usb_dev *udev, uint8_t config_index)
{
    static usb_winusb_handler winusb_handler;

    /* 初始化 IN 和 OUT 端点 */
    usbd_ep_setup(udev, (usb_desc_ep *)&winusb_config_desc.ep_out);
    usbd_ep_setup(udev, (usb_desc_ep *)&winusb_config_desc.ep_in);

    winusb_handler.packet_receive = 1U;
    winusb_handler.packet_sent = 1U;
    winusb_handler.receive_length = 0U;

    udev->dev.class_data[0] = (void *)&winusb_handler;

    return USBD_OK;
}

/*!
 * @brief      反初始化 WinUSB 类 (清理端点)
 */
static uint8_t winusb_deinit(usb_dev *udev, uint8_t config_index)
{
    usbd_ep_clear(udev, CUSTOM_IN_EP);
    usbd_ep_clear(udev, CUSTOM_OUT_EP);
    return USBD_OK;
}

/*!
 * @brief      数据发送完成回调
 */
static uint8_t winusb_in(usb_dev *udev, uint8_t ep_num)
{
    usb_transc *transc = &udev->dev.transc_in[EP_ID(ep_num)];
    usb_winusb_handler *winusb = (usb_winusb_handler *)udev->dev.class_data[0];

    if ((0U == transc->xfer_len % transc->max_len) && (0U != transc->xfer_len)) {
        usbd_ep_send(udev, ep_num, NULL, 0U);
    } else {
        winusb->packet_sent = 1U;
    }
    return USBD_OK;
}

/*!
 * @brief      数据接收完成回调
 * @details    这里目前包含了一段回环测试代码，业务层对接 CAN 时请替换掉。
 */
static uint8_t winusb_out(usb_dev *udev, uint8_t ep_num)
{
    usb_winusb_handler *winusb = (usb_winusb_handler *)udev->dev.class_data[0];

    winusb->packet_receive = 1U;
    /* 记录收到数据的长度 */
    winusb->receive_length = ((usb_core_driver *)udev)->dev.transc_out[ep_num].xfer_count;
    
    /* TODO: 移除这里的回环测试，替换为将 winusb->data 交给 can_protocol 解析 */
    if (winusb->receive_length > 0) {
        winusb_data_send(udev, winusb->data, winusb->receive_length);
    }

    return USBD_OK;
}

/* ========================================================================
 * 4. 对外接口 (给 App 层调用)
 * ======================================================================== */
void winusb_data_send(usb_dev *udev, uint8_t *buf, uint32_t len)
{
    usb_winusb_handler *winusb = (usb_winusb_handler *)udev->dev.class_data[0];

    if (len > 0U) {
        winusb->packet_sent = 0U;
        usbd_ep_send(udev, CUSTOM_IN_EP, buf, len);
    }
}

void winusb_data_receive(usb_dev *udev)
{
    usb_winusb_handler *winusb = (usb_winusb_handler *)udev->dev.class_data[0];

    winusb->packet_receive = 0U;
    winusb->packet_sent = 0U;

    usbd_ep_recev(udev, CUSTOM_OUT_EP, winusb->data, USB_CUSTOM_DATA_PACKET_SIZE);
}