#include <jni.h>
#include <string>
#include <vector>
#include "zLog.h"

#include "zVmEngine.h"
#include "zByteCodeReader.h"
#include "zTypeSystem.h"
#include "zVmOpcodes.h"
#include "zFunction.h"

// 示例外部函数：返回两个整数相加结果，用于 VM 外部调用测试。
extern "C" int fun_add(int a, int b) {
    return a + b;
};

// 示例外部函数：固定循环中累计两个参数，验证基础控制流。
extern "C" int fun_for(int a, int b) {
    int ret = 0;
    for(int i = 0; i < 5; i++){
        ret += a;
        ret += b;
    }
    return ret;
};

// 示例外部函数：循环调用 fun_add，验证嵌套调用链路。
extern "C" int fun_for_add(int a, int b) {
    int ret = 0;
    for(int i = 0; i < 5; i++){
        ret += fun_add(a, b);
    }
    return ret;
};

// 这里手动构造一下函数列表
static uint64_t ext_list[] = {
    (uint64_t)nullptr,
    (uint64_t)nullptr,
    (uint64_t)nullptr,
    (uint64_t)fun_add,
    (uint64_t)nullptr,
};


struct VmProgramData {
    std::vector<uint32_t> reg_id_list;
    std::vector<uint32_t> type_id_list;
    std::vector<uint32_t> branch_id_list;
    std::vector<uint32_t> inst_id_list;
    std::vector<uint64_t> branch_addr_runtime;
};

// 从候选路径加载 function_unencoded.txt，并转换为运行时程序数据结构。
// 若加载失败则返回 false，调用方可回退到硬编码程序。
static bool loadProgramFromUnencodedTxt(VmProgramData& program) {
    static const char* kCandidates[] = {
            "assest/function_unencoded.txt",
            "../assest/function_unencoded.txt",
            "../../assest/function_unencoded.txt"
    };

    zFunction function;
    bool loaded = false;
    for (const char* path : kCandidates) {
        if (function.loadUnencodedTxt(path)) {
            LOGI("load program from txt ok: %s", path);
            loaded = true;
            break;
        }
    }

    if (!loaded || function.empty()) {
        LOGW("load program from txt failed, use fallback hardcoded program");
        return false;
    }

    program.reg_id_list = function.regIdList();
    program.type_id_list = function.typeIdList();
    program.branch_id_list = function.branchIdList();
    program.inst_id_list = function.instIdList();
    program.branch_addr_runtime = function.buildRuntimeBranchAddrList(ext_list, sizeof(ext_list) / sizeof(ext_list[0]));
    return true;
}


static const uint32_t reg_id_list[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 };
static const uint32_t reg_id_count = sizeof(reg_id_list)/sizeof(uint32_t);
static const uint32_t type_id_count = 2;
static const uint32_t type_id_list[] = { 14, 4 };
static const uint32_t branch_id_count = 5;
uint32_t branch_id_list[] = { 55, 119, 71, 0, 101 };
static const uint32_t inst_id_count = 143;
uint32_t inst_id_list[] = {
        6, 0, 0, 0, 0,                                // OP_ALLOC_RETURN
        51, 0, 0, 0, 29, 31,                          // OP_ALLOC_VSP
        52, 1, 0, 31, 32, 31,                         // OP_BINARY_IMM       0x1dc98: sub sp, sp, #0x20
        13, 0, 31, 16, 29, 13, 0, 31, 24, 30,         // OP_SET_FIELD        0x1dc9c: stp x29, x30, [sp, #0x10]
        52, 4, 0, 31, 16, 29,                         // OP_BINARY_IMM       0x1dca0: add x29, sp, #0x10
        13, 1, 29, 4294967292, 0,                     // OP_SET_FIELD        0x1dca4: stur w0, [x29, #-4]
        13, 1, 31, 8, 1,                              // OP_SET_FIELD        0x1dca8: str w1, [sp, #8]
        13, 1, 31, 4, 4294967295,                     // OP_SET_FIELD        0x1dcac: str wzr, [sp, #4]
        13, 1, 31, 0, 4294967295,                     // OP_SET_FIELD        0x1dcb0: str wzr, [sp]
        17, 0,                                        // OP_BRANCH           0x1dcb4: b 0x1dcb8
        11, 1, 31, 0, 8,                              // OP_GET_FIELD        0x1dcb8: ldr w8, [sp]
        52, 65, 0, 8, 5, 8,                           // OP_BINARY_IMM       0x1dcbc: subs w8, w8, #5
        53, 10, 1,                                    // OP_BRANCH_IF_CC     0x1dcc0: b.ge 0x1dcf4
        17, 2,                                        // OP_BRANCH           0x1dcc4: b 0x1dcc8
        11, 1, 29, 4294967292, 0,                     // OP_GET_FIELD        0x1dcc8: ldur w0, [x29, #-4]
        11, 1, 31, 8, 1,                              // OP_GET_FIELD        0x1dccc: ldr w1, [sp, #8]
        55, 3,                                        // OP_BL               0x1dcd0: bl 0x42530
        11, 1, 31, 4, 8,                              // OP_GET_FIELD        0x1dcd4: ldr w8, [sp, #4]
        1, 4, 1, 8, 0, 8,                             // OP_BINARY           0x1dcd8: add w8, w8, w0
        13, 1, 31, 4, 8,                              // OP_SET_FIELD        0x1dcdc: str w8, [sp, #4]
        17, 4,                                        // OP_BRANCH           0x1dce0: b 0x1dce4
        11, 1, 31, 0, 8,                              // OP_GET_FIELD        0x1dce4: ldr w8, [sp]
        52, 4, 0, 8, 1, 8,                            // OP_BINARY_IMM       0x1dce8: add w8, w8, #1
        13, 1, 31, 0, 8,                              // OP_SET_FIELD        0x1dcec: str w8, [sp]
        17, 0,                                        // OP_BRANCH           0x1dcf0: b 0x1dcb8
        11, 1, 31, 4, 0,                              // OP_GET_FIELD        0x1dcf4: ldr w0, [sp, #4]
        11, 0, 31, 16, 29, 11, 0, 31, 24, 30,         // OP_GET_FIELD        0x1dcf8: ldp x29, x30, [sp, #0x10]
        52, 4, 0, 31, 32, 31,                         // OP_BINARY_IMM       0x1dcfc: add sp, sp, #0x20
        16, 1, 0,                                     // OP_RETURN           0x1dd00: ret
};




// SO 加载时自动执行：初始化 opcode 表、准备程序数据并直接运行一次 VM。
void __attribute__((constructor)) init_(void){
    LOGI("init_ start");

    uint64_t result = 0;
    initOpcodeTable();

    VmProgramData program;
    if (!loadProgramFromUnencodedTxt(program)) {
        program.reg_id_list.assign(reg_id_list, reg_id_list + reg_id_count);
        program.type_id_list.assign(type_id_list, type_id_list + type_id_count);
        program.branch_id_list.assign(branch_id_list, branch_id_list + branch_id_count);
        program.inst_id_list.assign(inst_id_list, inst_id_list + inst_id_count);
    }

    const uint32_t runtime_reg_count = static_cast<uint32_t>(program.reg_id_list.size());
    const uint32_t runtime_type_count = static_cast<uint32_t>(program.type_id_list.size());
    const uint32_t runtime_branch_count = static_cast<uint32_t>(program.branch_id_list.size());
    const uint32_t runtime_inst_count = static_cast<uint32_t>(program.inst_id_list.size());

    LOGI("program counts: reg=%u type=%u branch=%u inst=%u",
         runtime_reg_count,
         runtime_type_count,
         runtime_branch_count,
         runtime_inst_count);

    std::vector<VMRegSlot> register_decode_list(runtime_reg_count);
    for (uint32_t i = 0; i < runtime_reg_count; i++) {
        register_decode_list[i] = VMRegSlot{};
        register_decode_list[i].value = 0;
        register_decode_list[i].ownership = 0;
    }

    if (runtime_reg_count > 0) {
        register_decode_list[0].value = 2;   // w0 第一个参数
    }
    if (runtime_reg_count > 1) {
        register_decode_list[1].value = 4;   // w1 第二个参数
    }

    zTypeSystem typeManager;

    std::vector<TypeObject*> type_decode_list(runtime_type_count, nullptr);
    for (uint32_t i = 0; i < runtime_type_count; i++) {
        type_decode_list[i] = typeManager.createFromCode(program.type_id_list[i]);
    }

    if (!program.branch_addr_runtime.empty()) {
        LOGI("runtime branch_addr_list built, size=%u", static_cast<uint32_t>(program.branch_addr_runtime.size()));
    }

    zVmEngine engine;
    result = engine.execute(
            &result,
            runtime_reg_count,
            register_decode_list.data(),
            runtime_type_count,
            type_decode_list.data(),
            runtime_inst_count,
            program.inst_id_list.data(),
            runtime_branch_count,
            program.branch_id_list.data(),
            ext_list
    );

    LOGD("结果: %d", result);

    LOGI("init_ over");
}



