# ring_buffer — 設計與實作

## 模組責任與設計原理

以 count 區分空與滿，因此容量可全部使用；head/tail 環回，跨尾端分段搬移。

呼叫者提供儲存區，單一 main context；head/tail/count 管理 FIFO，跨尾端分兩段 memcpy，不覆寫未讀資料。

## 執行流程

```mermaid
flowchart TD
 N0["初始化"]
 N1["計算可用長度"]
 N2["分段複製"]
 N3["更新索引與 count"]
 N0 --> N1
 N1 --> N2
 N2 --> N3
```

流程為責任摘要，不是所有分支的控制流證明。

## 公開 API

| API | 回傳型別 | 參數宣告 | 用途摘要 |
| --- | --- | --- | --- |
| RingBuffer_Init | bool | RingBuffer_t *rb, uint8_t *storage, size_t capacity | 初始化 context 並檢查前置條件 |
| RingBuffer_Reset | void | RingBuffer_t *rb | 重設狀態；不等同硬體復原 |
| RingBuffer_GetCapacity | size_t | const RingBuffer_t *rb | 取得狀態或資料 |
| RingBuffer_GetUsed | size_t | const RingBuffer_t *rb | 取得狀態或資料 |
| RingBuffer_GetFree | size_t | const RingBuffer_t *rb | 取得狀態或資料 |
| RingBuffer_IsEmpty | bool | const RingBuffer_t *rb | 判斷條件 |
| RingBuffer_IsFull | bool | const RingBuffer_t *rb | 判斷條件 |
| RingBuffer_Write | size_t | RingBuffer_t *rb, const uint8_t *src, size_t length | 寫入資料 |
| RingBuffer_Read | size_t | RingBuffer_t *rb, uint8_t *dst, size_t length | 讀取資料 |
| RingBuffer_Peek | size_t | const RingBuffer_t *rb, uint8_t *dst, size_t length | 查看資料而不消耗 |

用途摘要依名稱及模組責任整理；精確前置條件見下節與原始 header。

## 資料結構與狀態

| 型別 | 分類 | 欄位或列舉值 |
| --- | --- | --- |
| RingBuffer_t | struct | uint8_t *storage |
| RingBuffer_t | struct | size_t capacity |
| RingBuffer_t | struct | size_t head |
| RingBuffer_t | struct | size_t tail |
| RingBuffer_t | struct | size_t count |

## 設定與常數

本模組頁面未列出獨立固定設定；執行期參數見功能表。

## 功能與對應設定

| 功能 / API | 對應設定或防護條件 | 回傳 / 行為 |
|---|---|---|
| `RingBuffer_MinSize` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `RingBuffer_IsValid` | `rb`、`storage`、`capacity`、`head`、`tail`、`count` | `false`、`true` |
| `RingBuffer_Advance` | `length` | 依 API 契約／下層結果 |
| `RingBuffer_Init` | `rb`、`storage`、`capacity` | `false`、`true` |
| `RingBuffer_Reset` | 無獨立設定列出 | `void` |
| `RingBuffer_GetCapacity` | 無獨立設定列出 | `0U` |
| `RingBuffer_GetUsed` | 無獨立設定列出 | `0U` |
| `RingBuffer_GetFree` | 無獨立設定列出 | `0U` |
| `RingBuffer_IsEmpty` | 無獨立設定列出 | `0U` |
| `RingBuffer_IsFull` | 無獨立設定列出 | 依 API 契約／下層結果 |
| `RingBuffer_Write` | `src`、`length`、`write_size`、`second_size` | `0U` |
| `RingBuffer_Peek` | `dst`、`length`、`read_size`、`second_size` | `0U` |
| `RingBuffer_Read` | `read_size` | `0U` |

設定欄包含執行期參數及狀態檢查識別字，並非皆為可調 Config。回傳欄為靜態擷取候選，非逐條件映射；完整條件見原始碼。

## 使用限制

呼叫者持有 storage；不允許 ISR 與 main 並行，不覆寫未讀資料。
