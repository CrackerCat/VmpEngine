#ifndef Z_VM_ENGINE_H
#define Z_VM_ENGINE_H

#include "zByteCodeReader.h"
#include "zTypeSystem.h"
#include <cstdint>
#include <map>


// ============================================================================
// 寄存器槽：24 字节
// ============================================================================
struct VMRegSlot {
    uint64_t value;          // 偏移 0：值或指针
    uint64_t reserved;       // 偏移 8：保留
    uint8_t  ownership;      // 偏移 16：1=需 VM free 槽内指针，0=否
    uint8_t  padding[7];     // 偏移 17：对齐填充
};

static_assert(sizeof(VMRegSlot) == 24, "VMRegSlot must be 24 bytes");

// ============================================================================
// 寄存器管理器
// ============================================================================
struct RegManager {
    uint32_t count;           // 寄存器个数
    uint32_t _pad;
    VMRegSlot slots[];        // 24 * count 字节（柔性数组）
};

// ============================================================================
// VaStruct（可变参数结构，用于参数填充）
// ============================================================================
struct VaStruct {
    void*     __stack;       // 栈参数指针
    void*     __gr_top;      // 通用寄存器顶部
    void*     __vr_top;      // 向量寄存器顶部
    int32_t   __gr_offs;     // 通用寄存器偏移
    int32_t   __vr_offs;     // 向量寄存器偏移
};

// ============================================================================
// VM 状态缓存
// ============================================================================
struct VmState {
    FunctionStructType* function_list;  // 函数类型信息
    uint32_t    register_count;         // 寄存器数量
    uint32_t    type_count;             // 类型数量
    uint32_t    inst_count;             // 指令数量（同时用作 param_count）
    uint32_t    branch_count;           // 分支表大小
    VMRegSlot*  register_list;          // 寄存器初值副本
    uint32_t*   inst_list;              // 指令列表
    uint32_t*   param_list;             // 分支表（同 branch_list）
    TypeObject** type_list;             // 类型列表
    uint64_t*    ext_list;
};

// ============================================================================
// VM 执行上下文（用于 opcode 处理函数）
// ============================================================================
// 标志位掩码（与 ARM64 NZCV 对应，低 4 bit：N,Z,C,V）
#define VM_FLAG_N  1u
#define VM_FLAG_Z  2u
#define VM_FLAG_C  4u
#define VM_FLAG_V  8u

struct VMContext {
    void*        ret_buffer;       // 返回值缓冲区
    uint32_t     register_count;   // 寄存器数量
    VMRegSlot*   registers;        // 寄存器数组
    uint32_t     type_count;       // 类型数量
    TypeObject** types;            // 类型数组
    uint32_t     inst_count;       // 指令数量
    uint32_t*    instructions;     // 指令数组
    uint32_t     branch_count;     // 分支表项数
    uint32_t*    branch_id_list;         // 分支表 branch_list[branchId]=targetPc
    uint64_t*    branch_addr_list;         //

    uint32_t     pc;               // 程序计数器
    uint32_t     branch_id;        // 当前分支 ID
    uint32_t     saved_branch_id;  // 保存的分支 ID
    uint64_t     ret_value;        // 返回值
    bool         running;          // 是否继续运行
    uint8_t      nzcv;             // 标志寄存器：N=bit0, Z=bit1, C=bit2, V=bit3（与 ARM64 一致）
};


// ============================================================================
// 寄存器管理器辅助函数
// ============================================================================
// 为指定寄存器数量分配连续寄存器管理块（含柔性数组区）。
RegManager* allocRegManager(uint32_t count);
// 释放寄存器管理块，并回收 ownership=1 槽位指向的堆内存。
void freeRegManager(RegManager* mgr);
// 获取指定下标寄存器槽地址。
VMRegSlot* getRegSlot(VMRegSlot* base, uint32_t index);

// ============================================================================
// 解码辅助函数
// ============================================================================

// 设置寄存器初值（对应 set_registers_inial_value）
// 根据临时 opcode 数组从字节码中读取初始值并写入寄存器表。
void setRegistersInitialValue(
    zByteCodeReader& reader,
    uint32_t initCount,
    uint32_t* tempOpcodeArray,
    TypeObject** typeList,
    VMRegSlot* registerList
);

// 从 VaStruct 填充参数到寄存器
// 按 ABI 规则从可变参数结构提取实参并写入目标寄存器区。
void fillParametersFromVa(
    VMRegSlot* registerList,
    FunctionStructType* functionList,
    VaStruct* va
);

// ============================================================================
// 虚拟机主类
// ============================================================================
class zVmEngine {
public:
    // 构造 VM 引擎并初始化 opcode 跳转表与统计状态。
    zVmEngine();

    // 析构 VM 引擎并清理内部缓存。
    ~zVmEngine();

    // 执行已解码程序：输入寄存器/类型/指令/分支等运行时数据并返回执行结果。
    uint64_t execute(
        void* retBuffer,
        uint32_t registerCount,
        VMRegSlot* registers,
        uint32_t typeCount,
        TypeObject** types,
        uint32_t instCount,
        uint32_t* instructions,
        uint32_t branchCount,
        uint32_t* branches,
        uint64_t* ext_list
    );

    // 解码并执行字节码
    // 若命中缓存则直接执行，否则先解码 bytecode 再执行。
    uint64_t decodeAndExecute(
        void* retBuffer,
        const uint8_t* bytecode,
        uint64_t bytecodeSize,
        uint64_t* externalInitArray,
        void* vaArgs
    );

    // 清除缓存
    // 释放缓存中的 VmState 与其附属资源。
    void clearCache();

    // 获取统计信息
    // 返回当前缓存命中/未命中和指令执行统计。
    struct Stats {
        uint64_t cacheHits;
        uint64_t cacheMisses;
        uint64_t instructionsExecuted;
    };
    // 获取统计信息快照。
    Stats getStats() const { return stats_; }

private:
    std::map<const uint8_t*, VmState*> cache_;
    zTypeSystem typeManager_;
    VMContext ctx_;
    Stats stats_;

    // 解码字节码
    // 将字节码解码为可执行的 VmState 结构。
    VmState* decode(
        const uint8_t* bytecode,
        uint64_t bytecodeSize,
        uint64_t* externalInitArray
    );

    // 执行
    // 使用指定寄存器区执行已解码状态，并写入返回缓冲。
    uint64_t executeState(
        VmState* state,
        VMRegSlot* registers,
        void* retBuffer
    );

    // 取当前 pc 的 opcode 并分发到处理函数。
    void dispatch();
};


#endif // Z_VM_ENGINE_H



