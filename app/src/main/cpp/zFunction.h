#ifndef Z_FUNCTION_H
#define Z_FUNCTION_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class zFunction {
public:
    // 从 function_unencoded.txt 风格文本中加载程序数据（寄存器/类型/分支/指令）。
    // 解析成功返回 true；当文件不存在、格式不匹配或关键数组缺失时返回 false。
    bool loadUnencodedTxt(const char* file_path);

    // 判断当前对象是否还没有可执行指令数据。
    bool empty() const;

    // 获取寄存器、类型、分支、指令四类 ID 列表的元素数量。
    uint32_t regIdCount() const;
    uint32_t typeIdCount() const;
    uint32_t branchIdCount() const;
    uint32_t instIdCount() const;

    // 以只读引用方式返回解析后的各类 ID 列表，避免额外拷贝。
    const std::vector<uint32_t>& regIdList() const;
    const std::vector<uint32_t>& typeIdList() const;
    const std::vector<uint32_t>& branchIdList() const;
    const std::vector<uint32_t>& instIdList() const;

    // 运行时构造分支地址表：按 branch_id_list_ 的长度生成数组，
    // 并用 ext_list 中同索引位置的地址填充；超出 ext_count 的位置保留为 0。
    std::vector<uint64_t> buildRuntimeBranchAddrList(const uint64_t* ext_list, size_t ext_count) const;

private:
    // 去除字符串两端空白字符，返回裁剪后的副本。
    static std::string trimCopy(const std::string& value);

    // 解析 "{1,2,3}" 形式的 32 位数组定义行。
    static bool parseArrayValues32(const std::string& line, std::vector<uint32_t>& values);

    // 解析 "{0x1,0x2,...}" 形式的 64 位数组定义行。
    static bool parseArrayValues64(const std::string& line, std::vector<uint64_t>& values);

    // 解析 "xxx = number;" 形式的标量定义行。
    static bool parseScalarUint32(const std::string& line, uint32_t& value);

private:
    std::vector<uint32_t> reg_id_list_;
    std::vector<uint32_t> type_id_list_;
    std::vector<uint32_t> branch_id_list_;
    std::vector<uint64_t> branch_addr_from_file_;
    std::vector<uint32_t> inst_id_list_;
    std::vector<std::vector<uint32_t>> inst_lines_;
};

#endif // Z_FUNCTION_H




