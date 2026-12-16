#include "SeqList.h"

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* ==========================================================================
 * 统一约定：
 *   - 对外位序 i 从 1 开始，内部下标 = i - 1
 *   - 合法范围：访问类 1 ≤ i ≤ length，插入 1 ≤ i ≤ length + 1
 *   - 状态类操作成功返回 true，失败返回 false，且不破坏原表
 *
 * TODO 完成顺序建议（[x] = 已写完；← 后面写的是这一步还差的）：
 *   [ ] 1. SeqList_Init / SeqList_Destroy / SeqList_Clear      ← 还差 Clear
 *   [ ] 2. SeqList_Length / IsEmpty / IsFull                   ← 还差 IsFull
 *   [x] 3. SeqList_GetElem / SetElem
 *   [x] 4. SeqList_Insert / Delete（配合 EnsureCapacity 处理扩容）
 *   [ ] 5. SeqList_LocateElem / PriorElem / NextElem          ← 还差 PriorElem / NextElem
 *   [ ] 6. SeqList_Traverse / Print                           ← 还差 Print
 *   [ ] 7. SeqList_Merge（依赖前面全部正确，最后写）
 *   另：SeqList_Equal 已写完；SeqList_Reserve 不在上面任何一步里，还没写
 * ========================================================================== */


/* ------------------------------ 内部辅助 ------------------------------ */

//保证 L 的容量至少为 min_capacity；不足时按倍增策略扩容
static bool SeqList_EnsureCapacity(SeqList *L, int min_capacity) {
    if (L == NULL || min_capacity < 0)      return false;

    // 满足要求就不动内存
    if (min_capacity <= L->capacity)        return true;

    // 从现有容量翻倍起步。capacity 为 0（没书架：已 Destroy 或 Init 失败）的表
    // 已被 SeqList_Insert 在入口拦下，这里取默认初值只是保险，正常流程走不到
    int new_capacity = (L->capacity > 0) ? L->capacity : SEQLIST_INIT_CAPACITY;

    // 一直翻倍到够用为止。INT_MAX / 2 是在问"再翻一倍会不会超出 int 上限（约 21.4 亿）"
    // 已知局限：min_capacity 大到翻倍会超出 int 上限时（约 10.7 亿以上），这里直接判失败；
    // 其实那个数本身没超上限（学习项目碰不到；想改的话：翻不动倍时就直接采用 min_capacity）
    while (new_capacity < min_capacity) {
        if (new_capacity > INT_MAX / 2)     return false;
        new_capacity *= 2;
    }

    // 【size_t 强转】显式标明“按字节数计算”。sizeof 的结果本身就是 size_t，
    // 不转的话 C 也会先把 int 转成 size_t 再乘，结果相同；
    // 真正必须转的是两边都是 int 的乘法，例如 (size_t)rows * cols * sizeof(ElemType)
    ElemType* new_data = (ElemType*)realloc(L->data, (size_t)new_capacity * sizeof(ElemType));
    if (new_data == NULL) return false;

    // 【成功后统一提交】数据与容量同时更新，保持 length ≤ capacity 的不变式
    L->data     = new_data;
    L->capacity = new_capacity;
    return true;
}

/* ------------------------------ 构造与销毁 ------------------------------ */

bool SeqList_Init(SeqList *L, int capacity) {
    // 约定：成功返回 true，失败返回 false。
    // 失败时 L 被置成"容量 0、未分配"状态（data == NULL、length == 0、capacity == 0）。
    // 它不是"空表"：空表是"有书架、没书"，这个状态是"连书架都没有"，不能往里插
    if (L == NULL) return false;

    // 先把 L 置成"未分配"状态：万一下面 malloc 失败，L 已经处在安全的失败状态
    L->data     = NULL;
    L->length   = 0;
    L->capacity = 0;

    // capacity <= 0（0 或负数）一律用默认值、不报错，这是 ADT 里定好的规则
    if (capacity <= 0) capacity = SEQLIST_INIT_CAPACITY;

    ElemType* buffer= (ElemType*)malloc((size_t)capacity * sizeof(ElemType));
    if (buffer == NULL) return false;

    // 分配成功写入成员
    L->data     = buffer;
    L->capacity = capacity;
    return true;
}

void SeqList_Destroy(SeqList *L) {
    if (L == NULL) return;

    // 三件套归零。
    // free 之后必须把 data 置 NULL：否则 data 指向一块已经还回去的内存（悬空指针），
    // 再 free 一次就是"二次释放"。置成 NULL 后，free(NULL) 按 C 的规定什么都不做，
    // 所以 Destroy 连续调两次也安全
    free(L->data);
    L->data = NULL;
    L->length = L->capacity = 0;
}

void SeqList_Clear(SeqList *L) {
    /* TODO: 只把 length 归零即可（容量与存储空间保留），
     *       若 ElemType 含指针，需先逐个释放所指对象 */
    (void)L;
}

/* ------------------------------ 状态与访问 ------------------------------ */

int SeqList_Length(const SeqList *L) {
    // L == NULL 时没有表可读，返回 0。
    // 读法：条件 ? 条件为真时的值 : 条件为假时的值
    // 代价：调用方分不清"空表"和"传了 NULL"，两者都得到 0
    return (L == NULL) ? 0 : L->length;
}

bool SeqList_IsEmpty(const SeqList *L) {
    // 本实现的选择：L == NULL 也算"空表"，返回 true（另一种合理做法是算非法、返回 false）
    // 两个条件的顺序不能反：|| 发现左边为真就不再算右边，
    // 所以先排除 NULL，后面的 L->length 才敢读
    return (L == NULL || L->length == 0);
}

bool SeqList_IsFull(const SeqList *L) {
    /* TODO: length == capacity */
    (void)L;
    return false;
}

bool SeqList_GetElem(const SeqList *L, int i, ElemType *e) {
    // 范围 1..length（访问类只能读已有的元素），不是 Insert 的 1..length+1。
    // 条件顺序不能反：先排除 L == NULL，后面的 L->length 才敢读。
    // e 必须非空：它是本函数唯一的输出（对比 SeqList_Delete，那里的 e 可以不传）
    if (L == NULL || e == NULL || i < 1 || i > L->length) return false;

    // 位序转下标：对外第 i 个 = 内部下标 i - 1
    *e = L->data[i - 1];
    return true;
}

bool SeqList_SetElem(SeqList *L, int i, ElemType e) {
    // 范围校验同 GetElem：只能改已有的元素，不能用它追加。
    // 不用判 L->data == NULL：没书架的表 length 是 0，任何 i 都过不了范围检查
    if (L == NULL || i < 1 || i > L->length) return false;

    // 位序转下标。这里的 L 不带 const，因为这个函数要改表
    L->data[i - 1] = e;
    return true;
}

bool SeqList_LocateElem(const SeqList *L, ElemType e, CompareFn compare, int *i) {
    // i 是输出参数，L 和 i 任一为 NULL 都没法工作
    if (L == NULL || i == NULL) return false;
    // compare 可以为 NULL，表示"按相等比较"，换成默认的 SeqList_Equal
    if (compare == NULL) compare = SeqList_Equal;

    // 顺序查找：从头到尾逐个比较，找到第一个就停。
    // compare 是回调：把"算不算相等"交给调用方传来的函数决定
    for (int idx = 0; idx < L->length; idx++) {
        if (compare(L->data[idx], e)) {
            // 下标转位序：内部下标 idx = 对外第 idx + 1 个
            *i = idx + 1;
            return true;
        }
    }
    *i = 0;  // 未命中时约定输出位序为 0
    return false;
}

bool SeqList_PriorElem(const SeqList *L, ElemType cur_e, ElemType *pre_e) {
    /* TODO(1): 先 LocateElem 找位序 k
     * TODO(2): 不存在或 k == 1（首元素无前驱）→ false
     * TODO(3): *pre_e = L->data[k - 2]，返回 true */
    (void)L;
    (void)cur_e;
    (void)pre_e;
    return false;
}

bool SeqList_NextElem(const SeqList *L, ElemType cur_e, ElemType *next_e) {
    /* TODO(1): 先 LocateElem 找位序 k
     * TODO(2): 不存在或 k == length（尾元素无后继）→ false
     * TODO(3): *next_e = L->data[k]，返回 true */
    (void)L;
    (void)cur_e;
    (void)next_e;
    return false;
}

/* -------------------------------- 修改 -------------------------------- */

bool SeqList_Insert(SeqList *L, int i, ElemType e) {
    // 插入位序合法区间是 1..length+1；i = length+1 等价于"在末尾追加"
    if (L == NULL || i < 1 || i > L->length + 1) return false;
    
    // 没书架的表（已 Destroy 或 Init 失败）不让它"复活"。
    // 活着的空表 data 不是 NULL，不受影响
    if (L->data == NULL) return false;

    // 先扩容再插入
    if (!SeqList_EnsureCapacity(L, L->length + 1)) return false;
    // 从后往前搬，给第 i 个位置腾出空格：j 是"目标格"，从表尾后面的空格（下标 length）开始，
    // 每个元素往后挪一格，一直挪到下标 i。方向不能反：从前往后搬会把第 i 个元素
    // 复制到后面所有位置（SeqList_Delete 是反方向，从前往后）
    for (int j = L->length; j >= i; j--) L->data[j] = L->data[j - 1];

    // 对外第 i 个位置 = 内部下标 i - 1
    L->data[i - 1] = e;
    L->length++;
    return true;
}

bool SeqList_Delete(SeqList *L, int i, ElemType *e) {
    // 范围 1..length。空表的 length 是 0，任何 i 都不合法，所以空表删除自然返回 false
    if (L == NULL || i < 1 || i > L->length) return false;

    // e 可以不传（NULL 表示"不关心被删掉的值"）；不判就写 *e 会解引用空指针、直接崩溃。
    // 必须先存值再搬移：搬移的第一步就会把 data[i - 1] 覆盖成下一个元素
    if (e != NULL) *e = L->data[i - 1];

    // 从前往后搬，把被删元素后面的每个元素往前挪一格：j 是"被搬的元素"的下标，
    // 从 i（第 i+1 个元素）搬到 length-1（最后一个），落到下标 j-1。
    // 方向不能反：从后往前搬会把后面的元素全变成最后一个元素（SeqList_Insert 是反方向）
    for (int j = i; j < L->length; j++) {
        L->data[j - 1] = L->data[j];
    }
    // 只减个数，容量不动。表尾那一格还留着旧数据的副本，不用清理：
    // length 之外的区域不算表的内容，下次插入会把它覆盖掉
    L->length--;
    return true;
}

bool SeqList_Reserve(SeqList *L, int new_capacity) {
    /* TODO(1): 校验 L != NULL、L->data != NULL（没书架的表不让它在这里"复活"）、
     *          new_capacity ≥ L->length（新书架至少装得下现有的书）
     * TODO(2): new_capacity 更小时属于缩容，也允许，但要说明是否支持
     * TODO(3): 自己调一次 realloc 到目标容量：realloc 会保留原有元素，不用手动"分配 + 拷贝 + 释放"。
     *          不能直接复用 EnsureCapacity —— 它只增不减，而且是翻倍，不是调到指定的数
     * TODO(4): new_capacity 为 0 要单独处理：本机实测 realloc(p, 0) 会直接释放内存并返回 NULL，
     *          若当成"分配失败"返回 false，L->data 就成了悬空指针。最简单：小于 1 的值一律判为非法 */
    (void)L;
    (void)new_capacity;
    return false;
}

/* -------------------------------- 遍历 -------------------------------- */

bool SeqList_Traverse(const SeqList *L, VisitFn visit) {
    // 参数带 const：承诺不改表。但编译器只管得住 length、capacity 和 data 指针本身，
    // 管不到 data 指向的元素（写 L->data[0] = 0 能编译通过），所以这里靠自己守约
    // visit 为 NULL 就没法遍历，直接失败
    if (L == NULL || visit == NULL) return false;
    
    // 按下标 0 → length-1 依次调用回调。回调返回 false 表示"提前停"，本函数跟着返回 false。
    // 空表一次都不进循环，返回 true。
    // 回调拿到的是元素的副本（VisitFn 的参数是值传递），所以回调改不了表里的元素
    for (int j = 0; j < L->length; j++) {
        if (!visit(L->data[j])) return false;
    }
    return true;
}

/* ------------------------------ 扩展操作 ------------------------------ */

bool SeqList_Merge(const SeqList *La, const SeqList *Lb, SeqList *Lc) {
    /* TODO(1): 校验三个指针非空；Lc 已是空表（或先 Clear）
     * TODO(2): SeqList_Reserve(Lc, La->length + Lb->length)
     * TODO(3): i、j 双指针比较，小者先放入 Lc，再把剩余部分整体追加
     * TODO(4): 全程只读 La、Lb */
    (void)La;
    (void)Lb;
    (void)Lc;
    return false;
}

/* ------------------------------ 辅助函数 ------------------------------ */

bool SeqList_Equal(ElemType a, ElemType b) {
    return a == b;
}

void SeqList_Print(const SeqList *L) {
    /* TODO: 打印形如 [1, 2, 3]，空表打印 []，末尾换行 */
    (void)L;
}