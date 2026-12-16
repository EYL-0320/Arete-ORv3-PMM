# Ring Buffer 使用範例

```c
#include "ring_buffer.h"
#include <assert.h>
int main(void) {
    uint8_t storage[5], out[5];
    RingBuffer_t rb = {0};
    const uint8_t input[] = {1,2,3,4,5,6};
    assert(RingBuffer_Init(&rb, storage, sizeof storage));
    assert(RingBuffer_Write(&rb,input,6)==5);
    assert(RingBuffer_Read(&rb,out,3)==3);
    assert(RingBuffer_Write(&rb,input,3)==3);
    assert(RingBuffer_Peek(&rb,out,5)==5);
    assert(out[0]==4 && out[1]==5 && out[2]==1);
    assert(RingBuffer_GetUsed(&rb)==5);
    return 0;
}
```

容量五可全部使用，無需保留空槽；寫入回傳實際長度，讀取消耗資料，Peek 不消耗。呼叫者必須維持 storage 有效且不重疊。不得在 ISR 與 main 同時操作。
