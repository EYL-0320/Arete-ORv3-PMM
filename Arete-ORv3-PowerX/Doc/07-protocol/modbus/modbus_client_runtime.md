# modbus_client_runtime — 設計與實作

## 模組責任與設計原理

將 Client 與 Binding 的交易狀態協調，先建立 Request 再由 caller 明確提交；TX 完成後才開始 Response Timeout。

RTU codec、CRC、function、client/server、frame assembler、binding 與 runtime 分離；CMake 明示未由 Application 啟用，硬體 timing provider 尚未合格。

## 執行流程

```mermaid
flowchart TD
 N0["檢查 session"]
 N1["建立 Request 與 TX guard"]
 N2["外部提交"]
 N3["核對 token"]
 N4["等待回應"]
 N5["合格 Reset"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
 N3 --> N4
 N4 --> N5
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| Modbus_ClientRuntime_Init | bool | Modbus_ClientRuntime_t *runtime, Modbus_TransportBinding_t *binding, bool quiescent, bool stale_data_isolated | 初始化 context 並檢查前置條件 |
| Modbus_ClientRuntime_Begin | Modbus_Result_t | Modbus_ClientRuntime_t *runtime, UART_Transport_TxToken_t token, uint32_t now_us, uint32_t tx_timeout_us, uint32_t response_timeout_us, uint8_t address, uint8_t function, uint16_t start_register, uint16_t quantity, const uint16_t *values, uint8_t *output, size_t capacity, size_t *written | 建立操作並登記交易狀態 |
| Modbus_ClientRuntime_CompleteTx | Modbus_Result_t | Modbus_ClientRuntime_t *runtime, UART_Transport_TxToken_t token, uint32_t completed_us | 確認 TX 完成事件 |
| Modbus_ClientRuntime_AcceptResponse | Modbus_Result_t | Modbus_ClientRuntime_t *runtime, const uint8_t *frame, size_t length, uint32_t now_us | 驗證並接收回應 |
| Modbus_ClientRuntime_Process | Modbus_Result_t | Modbus_ClientRuntime_t *runtime, uint32_t now_us | 推進非同步處理與狀態 |
| Modbus_ClientRuntime_Invalidate | void | Modbus_ClientRuntime_t *runtime | 使目前操作失效 |
| Modbus_ClientRuntime_Reset | Modbus_Result_t | Modbus_ClientRuntime_t *runtime, bool quiescent, bool stale_data_isolated | 重設狀態；不等同硬體復原 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| Modbus_ClientRuntime_t | struct | Modbus_Client_t client |
| Modbus_ClientRuntime_t | struct | Modbus_TransportBinding_t *binding |
| Modbus_ClientRuntime_t | struct | UART_Transport_TxToken_t active_token |
| Modbus_ClientRuntime_t | struct | bool initialized |
| Modbus_ClientRuntime_t | struct | bool fault |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

API 省略 `Modbus_ClientRuntime_` 前綴。此模組沒有獨立 timeout 預設值。

| 功能 | Config / 條件 | 執行行為 |
|---|---|---|
| Init | `quiescent=true`、`stale_data_isolated=true`；Binding 已啟用、TX Guard IDLE | 初始化 Client、清除 token 與 fault |
| Begin | `token > last_token` 且非 0；`tx_timeout_us` 1～INT32_MAX；Client 與 Guard IDLE | 建立 Request、啟動 TX Guard；不直接送出 |
| CompleteTx | `token=active_token` 且非 0；WAIT_TX_COMPLETE | 確認 TX 完成，轉入 WAIT_RESPONSE |
| AcceptResponse | WAIT_RESPONSE；`frame`、`length`、`now_us` | 交由 Client 驗證回應 |
| Process | `now_us`；目前 Client 狀態 | 等待 TX 時處理 Guard；其餘交由 Client |
| Invalidate | 已初始化 | 設定 fault，通知 Client 並使 Binding 失效 |
| Reset | quiescent、stale isolation；無進行中交易及殘留 RX | 重設 TX Guard、Client 與 active token |

| 設定 | 值 / 來源 |
|---|---|
| `tx_timeout_us` | 呼叫者設定，1～2,147,483,647 μs |
| `response_timeout_us` | 呼叫者設定，由 Client 驗證 |
| `active_token` | 初始 0；交易建立後保存 token |
| `quiescent` / `stale_data_isolated` | 外部確認，Init / Reset 要求 true |

## 錯誤處理

| 情境 | 回傳 | Fault |
|---|---|---|
| Context 無效／未初始化 | `MODBUS_INVALID_ARGUMENT` | 不新增 |
| Runtime fault 或 Binding 未啟用 | `MODBUS_TRANSPORT_ERROR` | Process 會 Invalidate |
| Begin 時非 IDLE 或已有 token | `MODBUS_INVALID_STATE` | 不新增 |
| Begin token 或 TX timeout 無效 | `MODBUS_INVALID_ARGUMENT` | 不新增 |
| BeginTx 失敗 | 下層結果；written 清零 | Invalidate |
| CompleteTx 狀態或 token 不符 | `MODBUS_TRANSPORT_ERROR` | Invalidate |
| Binding CompleteTx 失敗 | 下層結果 | Invalidate |
| TX 等待超時 | `MODBUS_TIMEOUT` | Invalidate |
| AcceptResponse 非 WAIT_RESPONSE | `MODBUS_INVALID_STATE` | 不新增 |
| Reset 未達靜止條件／交易中 | `MODBUS_INVALID_STATE` | 不新增 |
| Reset 存在殘留 RX | `MODBUS_TRANSPORT_ERROR` | Invalidate |

Response timeout 由 Client 處理；一般 Reset 不清除 fault。Init 失敗回傳 false。完整下層錯誤見對應模組。

## 使用限制

外部保證獨占、quiescence、stale isolation；提交失敗或不明確須 invalidate；fault 不可用一般 Reset 清除。

## 交易狀態（概念圖）

```mermaid
stateDiagram-v2
 [*] --> IDLE
 IDLE --> WAIT_TX_COMPLETE: Begin
 WAIT_TX_COMPLETE --> WAIT_RESPONSE: CompleteTx
 WAIT_RESPONSE --> Result: Response or timeout
 Result --> IDLE: Qualified Reset
 WAIT_TX_COMPLETE --> Fault: Transport error
 WAIT_RESPONSE --> Fault: Invalidate
```

Result 是結果集合而非實際 enum；Fault 是 runtime flag。Fault 後需重新建立合格 session。
