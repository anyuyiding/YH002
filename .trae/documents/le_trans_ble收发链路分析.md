# LE_TRANS 工程 BLE 收发链路分析

> 项目：`apps/demo/transfer`（`CONFIG_APP_LE_TRANS = 1`，LE slave）
> 目标：梳理该工程与 APP 通过 BLE 通信用到的函数、接收数据位置、发送数据位置
> 交付物：**纯分析文档，无代码改动**

---

## 1. 总体结论（速览）

| 问题 | 答案 |
|---|---|
| 应用入口 | [app_main.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\app_main.c#L182-L184) 选择 `le_trans` 应用 |
| BLE 协议栈初始化 | [app_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\app_trans.c#L115-L124) `le_trans_bt_start()` |
| GATT 属性表 | [ble_trans_profile.h](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans_profile.h#L20-L187) `trans_profile_data[]` |
| **接收数据位置** | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L468) `trans_att_write_callback()`（APP 写操作回调） |
| **发送数据位置** | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L129) `trans_uart_rx_to_ble()` 等，统一走 `ble_comm_att_send_data()` |
| 杰里私有协议(RCSP) | `RCSP_BTMATE_EN` 使能时走 ae01_02/ae02_02 特性，入口在 write 回调 case `0x0082` |

---

## 2. 应用启动与初始化流程（用到的函数链）

```
main()
  └─ main_app_get_name()                  app_main.c:182  → intent = "le_trans"
      └─ REGISTER_APPLICATION(app_le_trans)  app_trans.c:389 注册应用
          └─ le_trans_state_machine()     app_trans.c:217  → ACTION_LE_TRANS_MAIN
              └─ le_trans_app_start()     app_trans.c:176
                  ├─ le_trans_bt_start()  app_trans.c:115
                  │   └─ btstack_ble_start_before_init(&le_trans_data_config)
                  │       └─ le_trans_bt_ble_before_start_init()  ble_trans.c:746
                  │           └─ ble_comm_init(&trans_gatt_control_block)  ← 注册 GATT 控制块(回调)
                  ├─ btstack_init()
                  │   └─ [协议栈] BT_STATUS_INIT_OK 事件
                  │       └─ bt_comm_ble_status_event_handler()  app_comm_ble.c:254
                  │           └─ btstack_ble_start_after_init()
                  │               └─ le_trans_bt_ble_init()     ble_trans.c:857
                  │                   ├─ ble_comm_set_config_name()     设置广播名
                  │                   ├─ trans_server_init()            ble_trans.c:708
                  │                   │   ├─ ble_gatt_server_set_profile(trans_profile_data)
                  │                   │   └─ trans_adv_config_set()      组织 adv/rsp 包
                  │                   └─ ble_module_enable(1)           开广播
                  └─ le_trans_run_loop()  app_trans.c:149  消息循环（get_msg）
```

关键回调配置在 [app_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\app_trans.c#L56-L64)：

```c
static const ble_init_cfg_t le_trans_data_config = {
    .ble_profile_init        = comm_ble_profile_init,
    .bt_ble_before_start_init = le_trans_bt_ble_before_start_init,
    .bt_ble_init             = le_trans_bt_ble_init,
    .bt_ble_exit             = le_trans_bt_ble_exit,
    .ble_module_enable       = le_trans_ble_module_enable,
};
```

GATT 服务端控制块 [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L84-L116)：

```c
const gatt_server_cfg_t trans_server_init_cfg = {
    .att_read_cb  = &trans_att_read_callback,   // APP 读操作回调
    .att_write_cb = &trans_att_write_callback,  // APP 写操作回调（数据接收入口）
    .event_packet_handler = &trans_event_packet_handler,  // 连接/断开等事件
};
```

---

## 3. GATT 属性表（服务/特性一览）

由 [ble_trans_profile.h](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans_profile.h#L191-L212) 定义句柄，关键特性：

| 句柄 | UUID | 属性 | 用途 |
|---|---|---|---|
| 0x000a | ae01 | WRITE_WITHOUT_RESPONSE | **APP→设备 主数据接收通道** |
| 0x000c | ae02 | NOTIFY (CCC 0x000d) | **设备→APP 主数据发送通道** |
| 0x000f | ae03 | WRITE_WITHOUT_RESPONSE | APP→设备 第二接收通道（回环测试） |
| 0x0011 | ae04 | NOTIFY (CCC 0x0012) | 设备→APP 第二发送通道 |
| 0x0014 | ae05 | INDICATE (CCC 0x0015) | 设备→APP 第三发送通道（带应答） |
| 0x0017 | ae10 | READ\|WRITE | 测试读写缓冲 |
| 0x0042 | ae3b | WRITE_WITHOUT_RESPONSE | APP→设备 数据接收 |
| 0x0044 | ae3c | NOTIFY (CCC 0x0045) | 设备→APP 数据发送 |
| 0x0082 | ae01 | WRITE (RCSP) | **RCSP 私有协议 接收**（`RCSP_BTMATE_EN`） |
| 0x0084 | ae02 | NOTIFY (RCSP, CCC 0x0085) | **RCSP 私有协议 发送** |

服务：1800（设备名 2a00）、1801（服务变更 2a05）、ae30（数据收发主服务）、ae3a（附加收发）、ae00（RCSP）、180a（PnP ID 2a50）。

---

## 4. 接收数据位置（APP → 设备）

### 4.1 主入口：`trans_att_write_callback()`（[ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L468-L581)）

APP 对任何 DYNAMIC 写属性执行 Write 时都会进入此回调，按 `att_handle` 分发：

| case 句柄 | 处理内容 |
|---|---|
| `0x000a` (ae01) | **主接收通道**：打印 hexdump → 可选透传串口 `common_uart_send_data()` → LED 测试 |
| `0x000f` (ae03) | 回环测试：收到的数据原样发回 ae05（`ble_comm_att_send_data` 0x0014） |
| `0x0042` (ae3b) | 接收通道，仅打印 |
| `0x0017` (ae10) | 读写测试缓冲 |
| `0x0082` (ae01_02, RCSP) | **RCSP 协议数据**：`ble_gatt_server_receive_update_data(NULL, buffer, buffer_size)` 交给 RCSP 协议栈 |
| CCC 句柄们 | 记录订阅状态 `ble_gatt_server_characteristic_ccc_set()` |

### 4.2 读操作：`trans_att_read_callback()`（[ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L378-L444)）

APP 主动 READ 时进入，返回：设备名(0x0003)、测试缓冲(0x0017)、PnP ID(0x001a)、各 CCC 状态。

### 4.3 串口方向（非 BLE 但相关）

`common_uart_regiest_receive_callback(trans_uart_rx_to_ble)` 在连接建立时注册（[ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L284-L287)），串口收到的数据直接转发到 BLE。

---

## 5. 发送数据位置（设备 → APP）

所有发送共用两个底层接口：

- **普通数据**：`ble_comm_att_send_data(con_handle, 特性句柄, buf, len, ATT_OP_AUTO_READ_CCC)` → Notify/Indicate
- **RCSP 数据**：`ble_gatt_server_set_update_send(con_handle, 特性句柄, ATT_OP_AUTO_READ_CCC)`

### 5.1 发送入口清单

| 函数 | 位置 | 说明 |
|---|---|---|
| `trans_uart_rx_to_ble()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L129-L138) | 串口数据 → 发送到 ae02(0x000c)。发送前检查：连接存在 + `ble_comm_att_check_send()` 有发送空间 + CCC 已订阅 |
| ae03 回环发送 | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L538-L542) | 收到的 ae03 数据发到 ae05(0x0014) |
| `trans_test_send_data()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L764-L808) | 测试定时发包（`TEST_TRANS_CHANNEL_DATA`=1 时） |
| RCSP 发送 | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L548) | CCC(0x0085) 写入时 `ble_gatt_server_set_update_send` 打开 RCSP 发送 |

### 5.2 发送前的条件检查（重要）

```c
if (trans_con_handle                                   // 已建立连接
    && ble_comm_att_check_send(trans_con_handle, size) // ATT 发送缓冲有空间
    && ble_gatt_server_characteristic_ccc_get(con, 0x000d)) {  // APP 已订阅 Notify
    ble_comm_att_send_data(con, 0x000c, packet, size, ATT_OP_AUTO_READ_CCC);
}
```

---

## 6. 连接/事件管理（用到的函数）

| 函数 | 位置 | 作用 |
|---|---|---|
| `trans_event_packet_handler()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L249-L357) | GATT 事件总回调：连接完成(存 `trans_con_handle`、注册串口回调)、断开(清 handle)、加密变更(回连恢复 CCC)、MTU 交换、连接参数更新等 |
| `trans_resume_all_ccc_enable()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L171-L186) | 回连成功后主动打开所有 CCC |
| `trans_send_connetion_updata_deal()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L151-L158) | 请求连接参数更新 |
| `trans_flow_enable()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L821-L834) | ATT 流控（`ATT_DATA_RECIEVT_FLOW`=1 时生效） |
| `trans_disconnect()` | [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L726-L732) | 主动断开 |

---

## 7. 与杰里自定义协议（RCSP）的关系

工程内已内置 JL 私有协议 **RCSP**（`RCSP_BTMATE_EN` 控制）：

- 订阅触发：APP 写 CCC 0x0085 → [ble_trans.c](file:///g:\maigo-项目\AW33N\YH001\YH001\apps\demo\transfer\examples\trans_data\ble_trans.c#L545-L563) 中 `rcsp_init()` + `rcsp_dev_select(RCSP_BLE)` 启动 RCSP 协议栈
- 接收：APP 写 0x0082 → `ble_gatt_server_receive_update_data()` 送入 RCSP 协议栈
- 发送：`ble_gatt_server_set_update_send()` 通知 RCSP 数据走 ae02_02 特性

若后续要在本工程实现类似 dongle 的 `4A 4C ... ED` 自定义帧协议，**推荐挂接点**：
- 接收：在 `trans_att_write_callback()` 的 `0x000a` (ae01) case 中做帧解析（与 dongle 的 `dongle_custom_hid_rx_handler` 同思路）
- 发送：封装一个发送函数，内部调 `ble_comm_att_send_data(trans_con_handle, 0x000c, ...)` 并分包（BLE 单包受 MTU 限制，需按 MTU-3 分包）

---

## 8. 假设与说明

- 分析基于当前代码 `CONFIG_APP_LE_TRANS = 1`、`RCSP_BTMATE_EN` 的实际编译配置（RCSP 相关代码在宏使能时编译）
- `ATT_LOCAL_MTU_SIZE`、`CONFIG_BLE_HIGH_SPEED` 等参数在 `app_config.h` 统一控制，影响单包数据长度
- 本次交付纯分析，**不改动任何代码**

## 9. 验证方式

- 文档审阅：确认函数链、接收/发送入口与实际代码一致
- 如需实测：用 nRF Connect / JL APP 连接设备，写 ae01(0x000a) 观察串口/日志打印；订阅 ae02(0x000c) Notify 观察设备上行数据
