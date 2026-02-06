#ifndef Z_TYPE_SYSTEM_H
#define Z_TYPE_SYSTEM_H

#include "zByteCodeReader.h"
#include <cstdint>
#include <vector>


// ============================================================================
// 类型种类枚举 (对应 IDA 中的 type_kind)
// ============================================================================
enum TypeKind : uint32_t {
    TYPE_KIND_INT16_SIGNED   = 0,   // int16_t
    TYPE_KIND_INT8_SIGNED    = 1,   // int8_t
    TYPE_KIND_INT16_UNSIGNED = 2,   // uint16_t
    TYPE_KIND_INT8_UNSIGNED  = 3,   // uint8_t (实际用于 1 字节)
    TYPE_KIND_INT32_SIGNED   = 4,   // int32_t
    TYPE_KIND_INT32_UNSIGNED = 5,   // uint32_t
    TYPE_KIND_INT64_UNSIGNED = 6,   // uint64_t
    TYPE_KIND_INT64_SIGNED   = 7,   // int64_t
    TYPE_KIND_FLOAT64        = 8,   // double
    TYPE_KIND_FLOAT32        = 9,   // float
    TYPE_KIND_POINTER        = 10,  // 指针
    TYPE_KIND_INTEGER_WIDTH  = 11,  // 带位宽的整数
    TYPE_KIND_CALL_TYPE      = 12,  // 函数调用类型
    TYPE_KIND_STRUCT         = 13,  // 结构体/函数类型
    TYPE_KIND_ARRAY_ELEM     = 14,  // 数组元素类型
    TYPE_KIND_PTR_TYPE       = 15,  // 指针类型
    TYPE_KIND_ARRAY_DIM      = 16,  // 数组维度类型
};

// ============================================================================
// 类型编码枚举 (字节码中的类型标签)
// ============================================================================
enum TypeTag : uint32_t {
    TYPE_TAG_INT8_SIGNED     = 0,   // kind = 1
    TYPE_TAG_INT16_SIGNED    = 1,   // kind = 0
    TYPE_TAG_INT64_UNSIGNED  = 2,   // kind = 7
    TYPE_TAG_INT32_SIGNED_2  = 4,   // kind = 4
    TYPE_TAG_FUNC_STRUCT     = 5,   // kind = 13 (函数/结构体)
    TYPE_TAG_INTEGER_WIDTH   = 6,   // kind = 11
    TYPE_TAG_PTR_TYPE        = 7,   // kind = 15
    TYPE_TAG_ARRAY_DIM       = 8,   // kind = 16
    TYPE_TAG_ARRAY_ELEM      = 9,   // kind = 14
    TYPE_TAG_POINTER         = 0xA, // kind = 10
    TYPE_TAG_INT16_UNSIGNED  = 0xB, // kind = 2
    TYPE_TAG_FUNC_STRUCT_2   = 0xC, // kind = 13
    TYPE_TAG_INT32_UNSIGNED  = 0xD, // kind = 5
    TYPE_TAG_INT64_SIGNED    = 0xE, // kind = 6
    TYPE_TAG_FLOAT32         = 0xF, // kind = 9
    TYPE_TAG_FLOAT64         = 0x11,// kind = 8
    TYPE_TAG_FUNC_STRUCT_3   = 0x13,// kind = 13
    TYPE_TAG_CALL_TYPE       = 0x14,// kind = 12
    TYPE_TAG_INT8_UNSIGNED   = 0x15,// kind = 3
};

// 前向声明
struct TypeObject;

// ============================================================================
// 类型 vtable（虚函数表）
// ============================================================================
struct TypeVTable {
    void* _destructor;                                    // 偏移 0: 析构函数
    void* _destructor_call;                               // 偏移 8: 析构调用
    uint32_t (*_get_type_kind)(TypeObject*);              // 偏移 16: 获取类型种类
    uint32_t (*_get_type_size)(TypeObject*);              // 偏移 24/32: 获取类型大小
    uint32_t (*_get_type_alignment)(TypeObject*);         // 偏移 32/40: 获取对齐
};

// ============================================================================
// 基础类型对象
// ============================================================================
struct TypeObject {
    TypeVTable* vtable;       // 偏移 0: 虚函数表指针
    uint32_t kind;            // 偏移 8: 类型种类
    uint32_t size;            // 类型大小（字节）
    uint32_t bit_width;       // 对于整数类型，位宽（偏移 12）
    uint32_t alignment;       // 对齐要求
    bool     is_signed;       // 是否有符号
    bool     is_float;        // 是否浮点
    uint8_t  padding[2];      // 对齐填充

    // 获取类型大小（通过 vtable 或直接返回）
    uint32_t getSize() const {
        if (vtable && vtable->_get_type_size) {
            return vtable->_get_type_size(const_cast<TypeObject*>(this));
        }
        return size;
    }

    // 获取类型种类
    uint32_t getKind() const {
        if (vtable && vtable->_get_type_kind) {
            return vtable->_get_type_kind(const_cast<TypeObject*>(this));
        }
        return kind;
    }
};

// ============================================================================
// 函数/结构体类型（kind = 13）
// ============================================================================
struct FunctionStructType : TypeObject {
    uint8_t  has_return;      // 偏移 12: 是否有返回值
    uint8_t  is_vararg;       // 偏移 13: 是否变参
    uint8_t  is_complete;     // 偏移 14: 是否完整
    uint8_t  _pad;
    uint32_t param_count;     // 偏移 16: 参数数量
    TypeObject** param_list;  // 偏移 24: 参数类型列表
    uint32_t* param_offsets;  // 偏移 32/40: 参数偏移列表
    char* name;               // 偏移 40/48: 名称
};

// ============================================================================
// 指针类型（kind = 15）
// ============================================================================
struct PointerType : TypeObject {
    TypeObject* pointee_type; // 偏移 16: 指向的类型
};

// ============================================================================
// 数组类型（kind = 14/16）
// ============================================================================
struct ArrayType : TypeObject {
    uint32_t element_count;   // 偏移 12: 元素数量
    TypeObject* element_type; // 偏移 16: 元素类型
};

// ============================================================================
// 函数调用类型（kind = 12）
// ============================================================================
struct CallType : TypeObject {
    uint8_t  has_return;      // 偏移 12: 是否有返回值
    uint8_t  _pad[3];
    TypeObject* return_type;  // 偏移 16: 返回类型
    uint32_t param_count;     // 偏移 24: 参数数量
    TypeObject** param_list;  // 偏移 32: 参数类型列表
};

// ============================================================================
// 带位宽的整数类型（kind = 11）
// ============================================================================
struct IntegerWidthType : TypeObject {
    // bit_width 字段已在基类中定义
};


// ============================================================================
// vtable 实现函数
// ============================================================================

// 基础类型 vtable 函数
// 返回基础类型的 kind 字段。
uint32_t basicType_getKind(TypeObject* type);
// 返回基础类型的字节大小（按 kind 推导）。
uint32_t basicType_getSize(TypeObject* type);
// 返回基础类型的对齐值（默认与大小一致）。
uint32_t basicType_getAlignment(TypeObject* type);

// 函数/结构体类型 vtable 函数
// 返回函数/结构体类型的 kind。
uint32_t funcStructType_getKind(TypeObject* type);
// 返回函数/结构体类型的大小（由解码阶段或对齐计算阶段确定）。
uint32_t funcStructType_getSize(TypeObject* type);

// 指针类型 vtable 函数
// 返回指针包装类型的 kind。
uint32_t pointerType_getKind(TypeObject* type);
// 返回指针类型大小（64 位环境固定为 8）。
uint32_t pointerType_getSize(TypeObject* type);

// 数组类型 vtable 函数
// 返回数组类型的 kind（TYPE_KIND_ARRAY_ELEM 或 TYPE_KIND_ARRAY_DIM）。
uint32_t arrayType_getKind(TypeObject* type);
// 返回数组总大小（元素大小 * 元素个数）。
uint32_t arrayType_getSize(TypeObject* type);

// 调用类型 vtable 函数
// 返回调用类型的 kind。
uint32_t callType_getKind(TypeObject* type);
// 返回调用类型大小（当前按函数指针大小处理）。
uint32_t callType_getSize(TypeObject* type);

// ============================================================================
// 全局 vtable
// ============================================================================
extern TypeVTable g_basicTypeVTable;
extern TypeVTable g_funcStructTypeVTable;
extern TypeVTable g_pointerTypeVTable;
extern TypeVTable g_arrayTypeVTable;
extern TypeVTable g_callTypeVTable;

// ============================================================================
// 类型管理器
// ============================================================================
class zTypeSystem {
public:
    // 构造类型系统实例。
    zTypeSystem();

    // 析构类型系统并释放内部托管的类型对象。
    ~zTypeSystem();

    // 创建预定义类型
    // 创建 8 位整数类型（有符号/无符号）。
    TypeObject* createInt8(bool isSigned = true);
    // 创建 16 位整数类型（有符号/无符号）。
    TypeObject* createInt16(bool isSigned = true);
    // 创建 32 位整数类型（有符号/无符号）。
    TypeObject* createInt32(bool isSigned = true);
    // 创建 64 位整数类型（有符号/无符号）。
    TypeObject* createInt64(bool isSigned = true);
    // 创建 32 位浮点类型。
    TypeObject* createFloat32();
    // 创建 64 位浮点类型。
    TypeObject* createFloat64();
    // 创建通用指针基础类型。
    TypeObject* createPointer();
    
    // 创建复杂类型
    // 创建带自定义位宽的整数类型。
    TypeObject* createIntegerWidth(uint32_t bitWidth);
    // 创建函数/结构体描述类型并预分配参数槽。
    FunctionStructType* createFunctionStruct(bool hasReturn, uint32_t paramCount);
    // 创建指向给定类型的指针类型对象。
    PointerType* createPointerType(TypeObject* pointeeType);
    // 创建数组类型对象（元素个数 + 元素类型 + kind）。
    ArrayType* createArrayType(uint32_t elementCount, TypeObject* elementType, uint32_t kind);
    // 创建调用签名类型（返回值与参数列表）。
    CallType* createCallType(bool hasReturn, TypeObject* returnType, uint32_t paramCount);

    // 从类型编码创建类型
    // 根据外部编码值快速创建对应基础类型。
    TypeObject* createFromCode(uint32_t code);

    // 从字节码解码类型表（完整实现）
    // 按 VM 编码协议解码 count 个类型对象并返回类型数组。
    TypeObject** decodeTypeList(zByteCodeReader& reader, uint32_t count);

    // 释放类型
    // 释放单个类型对象及其内部附属内存。
    void freeType(TypeObject* type);
    // 释放类型数组容器（不重复释放由类型系统托管的对象）。
    void freeTypeList(TypeObject** types, uint32_t count);

    // 获取类型大小
    // 获取类型的字节大小（null 时给出默认宽度）。
    static uint32_t getTypeSize(TypeObject* type);

    // 获取类型对齐
    // 获取类型对齐值（优先走 vtable，对齐缺省回退到大小）。
    static uint32_t getTypeAlignment(TypeObject* type);
    
    // 计算结构体对齐（对应 vm_calc_alignment_1）
    // 计算结构体成员偏移、最终大小与最大对齐。
    static void calcStructAlignment(TypeObject* type);

private:
    // 分配基础类型对象并纳入托管列表。
    TypeObject* allocType();
    // 分配函数/结构体类型对象并纳入托管列表。
    FunctionStructType* allocFunctionStructType();
    // 分配指针类型对象并纳入托管列表。
    PointerType* allocPointerType();
    // 分配数组类型对象并纳入托管列表。
    ArrayType* allocArrayType();
    // 分配调用类型对象并纳入托管列表。
    CallType* allocCallType();
    
    // 解码辅助函数
    // 解码一个基础类型标签。
    TypeObject* decodeBasicType(uint32_t typeTag);
    // 解码函数/结构体类型定义。
    TypeObject* decodeFunctionStructType(zByteCodeReader& reader, TypeObject** typeList, uint32_t currentIdx);
    // 解码带位宽整数类型。
    TypeObject* decodeIntegerWidthType(zByteCodeReader& reader);
    // 解码指针类型。
    TypeObject* decodePointerType(zByteCodeReader& reader, TypeObject** typeList);
    // 解码数组类型。
    TypeObject* decodeArrayType(zByteCodeReader& reader, TypeObject** typeList, uint32_t kind);
    // 解码调用签名类型。
    TypeObject* decodeCallType(zByteCodeReader& reader, TypeObject** typeList);
    
    // 确保类型已初始化（懒加载）
    // 对前向引用场景按需初始化 typeList[index]。
    TypeObject* ensureTypeInitialized(TypeObject** typeList, uint32_t index);
    
    std::vector<TypeObject*> allocatedTypes_;
};


#endif // Z_TYPE_SYSTEM_H



