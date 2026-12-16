# uart_transport_config — 設計與實作

## 模組責任與設計原理

以 ring、staging、event、timeout 與 tracked TX 分離資料和硬體生命週期；完成事件不等於 Modbus wire timing。



## 執行流程

```mermaid
flowchart TD
 N0["檢查輸入與 context"]
 N1["執行模組操作"]
 N2["更新狀態或輸出"]
 N3["回傳結果"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| UART_Transport_Parity_t | enum | UART_TRANSPORT_PARITY_NONE = 0 |
| UART_Transport_Parity_t | enum | UART_TRANSPORT_PARITY_EVEN |
| UART_Transport_PortConfig_t | struct | uint32_t baud_rate |
| UART_Transport_PortConfig_t | struct | uint8_t data_bits |
| UART_Transport_PortConfig_t | struct | uint8_t stop_bits |
| UART_Transport_PortConfig_t | struct | UART_Transport_Parity_t parity |
| UART_Transport_PortConfig_t | struct | UART_Transport_Mode_t rx_mode |
| UART_Transport_PortConfig_t | struct | UART_Transport_Mode_t tx_mode |
| UART_Transport_PortConfig_t | struct | bool rs485 |
| UART_Transport_PortConfig_t | struct | size_t rx_ring_size |
| UART_Transport_PortConfig_t | struct | size_t tx_ring_size |
| UART_Transport_PortConfig_t | struct | size_t rx_staging_size |
| UART_Transport_PortConfig_t | struct | size_t tx_staging_size |
| UART_Transport_PortConfig_t | struct | size_t max_tx_frame_size |
| UART_Transport_PortConfig_t | struct | size_t tx_frame_queue_depth |

## 設定與常數

| 名稱 | 設定值 |
| --- | --- |
| UART_TRANSPORT_DMA_ALIGNMENT | 16U |
| UART_TRANSPORT_TX_FRAME_QUEUE_DEPTH | 16U |
| UART_TRANSPORT_UPSTREAM_BAUD_RATE | 115200U |
| UART_TRANSPORT_UPSTREAM_RX_RING_SIZE | 1024U |
| UART_TRANSPORT_UPSTREAM_TX_RING_SIZE | 1024U |
| UART_TRANSPORT_UPSTREAM_RX_STAGING_SIZE | 256U |
| UART_TRANSPORT_UPSTREAM_TX_STAGING_SIZE | 256U |
| UART_TRANSPORT_DOWNSTREAM_BAUD_RATE | 115200U |
| UART_TRANSPORT_DOWNSTREAM_RX_RING_SIZE | 1024U |
| UART_TRANSPORT_DOWNSTREAM_TX_RING_SIZE | 1024U |
| UART_TRANSPORT_DOWNSTREAM_RX_STAGING_SIZE | 256U |
| UART_TRANSPORT_DOWNSTREAM_TX_STAGING_SIZE | 256U |
| UART_TRANSPORT_DAISY_BAUD_RATE | 9600U |
| UART_TRANSPORT_DAISY_RX_RING_SIZE | 512U |
| UART_TRANSPORT_DAISY_TX_RING_SIZE | 512U |
| UART_TRANSPORT_DAISY_RX_STAGING_SIZE | 128U |
| UART_TRANSPORT_DAISY_TX_STAGING_SIZE | 128U |
| UART_TRANSPORT_TOTAL_PAYLOAD_BYTES | ( \ |

## 使用限制

使用時須符合 API 契約及功能表的防護條件。
