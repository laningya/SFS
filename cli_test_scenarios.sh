#!/usr/bin/env bash
set -euo pipefail

build_dir="cmake-build-debug"
binary="${build_dir}/fs"

echo "[build] Configuring and building project..."
cmake -S . -B "${build_dir}"
cmake --build "${build_dir}"

if [[ ! -x "${binary}" ]]; then
  echo "[error] Expected binary '${binary}' not found or not executable." >&2
  exit 1
fi

if ! command -v python3 >/dev/null 2>&1; then
  echo "[error] python3 is required to generate large payloads." >&2
  exit 1
fi

run_scenario() {
  local title=$1
  shift
  local commands=("$@")

  echo
  echo "===== ${title} ====="
  echo "[commands]"
  for cmd in "${commands[@]}"; do
    echo "  ${cmd}"
  done

  {
    for cmd in "${commands[@]}"; do
      printf '%s\n' "${cmd}"
    done
    echo "exit"
  } | "${binary}" | sed 's/^/  | /'
}

long_name="12345678901234567890123456789012"

big_payload=$(python3 - <<'PY'
import sys
sys.stdout.write("A"*5000)
PY
)

larger_payload=$(python3 - <<'PY'
import sys
sys.stdout.write("B"*9000)
PY
)

run_scenario "Format and baseline operations" \
  "format" \
  "create foo" \
  "write foo hello world" \
  "read foo" \
  "stat foo" \
  "create temp" \
  "write temp scratch data" \
  "delete temp" \
  "ls" \
  "fdisk"

run_scenario "Mount persistence" \
  "read foo" \
  "stat foo" \
  "ls"

run_scenario "Rename and reuse" \
  "mv foo bar" \
  "read bar" \
  "stat bar" \
  "create foo" \
  "write foo new data after rename" \
  "ls" \
  "delete bar" \
  "ls" \
  "fdisk"

run_scenario "Large file growth" \
  "create big" \
  "write big ${big_payload}" \
  "stat big" \
  "write big ${larger_payload}" \
  "stat big" \
  "read big" \
  "fdisk"

run_scenario "Error handling guardrails" \
  "create foo" \
  "write missing should_fail" \
  "read missing" \
  "delete missing" \
  "mv foo foo" \
  "mv foo big" \
  "create ${long_name}" \
  "stat missing" \
  "ls" \
  "fdisk"

bulk_commands=(
  "format"
  "fdisk"
)

for i in $(seq 0 15); do
  bulk_commands+=("create bulk${i}")
  bulk_commands+=("write bulk${i} file_${i}_payload")
done

bulk_commands+=("ls" "fdisk")

for i in $(seq 0 15); do
  bulk_commands+=("delete bulk${i}")
done

bulk_commands+=("ls" "fdisk")

run_scenario "Bulk allocation and cleanup" "${bulk_commands[@]}"

# 测试场景：重复创建删除压力测试
stress_commands=("format")
for i in $(seq 1 100); do
  stress_commands+=("create stress_file")
  stress_commands+=("write stress_file iteration_${i}_content")
  stress_commands+=("read stress_file")
  stress_commands+=("delete stress_file")
  if (( i % 20 == 0 )); then
    stress_commands+=("fdisk")
  fi
done
stress_commands+=("ls" "fdisk")

run_scenario "Stress test - 100 create/delete cycles" "${stress_commands[@]}"

# 测试场景：文件名边界测试
boundary_commands=(
  "format"
  "create a"
  "create ab"
  "create abc"
  "create 1234567890123456789012345678901"
  "write a single_char_name"
  "write 1234567890123456789012345678901 max_length_name_content"
  "read a"
  "read 1234567890123456789012345678901"
  "ls"
  "stat a"
  "stat 1234567890123456789012345678901"
  "fdisk"
)

run_scenario "Filename boundary tests" "${boundary_commands[@]}"

# 测试场景：多文件并发存在
concurrent_commands=("format")
for i in $(seq 0 49); do
  concurrent_commands+=("create file${i}")
  concurrent_commands+=("write file${i} content_for_file_${i}")
done
concurrent_commands+=("ls" "fdisk")

# 验证所有文件内容
for i in $(seq 0 49); do
  concurrent_commands+=("read file${i}")
done

# 删除部分文件
for i in $(seq 0 24); do
  concurrent_commands+=("delete file${i}")
done
concurrent_commands+=("ls" "fdisk")

# 删除剩余文件
for i in $(seq 25 49); do
  concurrent_commands+=("delete file${i}")
done
concurrent_commands+=("ls" "fdisk")

run_scenario "50 concurrent files management" "${concurrent_commands[@]}"

# 测试场景：重命名链测试
rename_commands=(
  "format"
  "create original"
  "write original initial_content"
  "mv original renamed1"
  "read renamed1"
  "mv renamed1 renamed2"
  "read renamed2"
  "mv renamed2 renamed3"
  "read renamed3"
  "stat renamed3"
  "ls"
  "fdisk"
)

run_scenario "Rename chain test" "${rename_commands[@]}"

# 测试场景：覆盖写入测试
overwrite_commands=(
  "format"
  "create data"
  "write data first_version"
  "read data"
  "stat data"
  "write data second_version_longer"
  "read data"
  "stat data"
  "write data short"
  "read data"
  "stat data"
  "fdisk"
)

run_scenario "Overwrite data test" "${overwrite_commands[@]}"

# 测试场景：最大文件大小测试
max_size_payload=$(python3 - <<'PY'
import sys
# 接近最大文件大小：15个块 * 4096字节 = 61440字节
sys.stdout.write("X" * 61000)
PY
)

maxsize_commands=(
  "format"
  "create maxfile"
  "write maxfile ${max_size_payload}"
  "stat maxfile"
  "fdisk"
  "read maxfile"
)

run_scenario "Maximum file size test" "${maxsize_commands[@]}"

# 测试场景：碎片化测试（创建、删除交替）
fragmentation_commands=("format")
for i in $(seq 0 19); do
  fragmentation_commands+=("create frag${i}")
  fragmentation_commands+=("write frag${i} payload_${i}")
done
fragmentation_commands+=("fdisk")

# 删除偶数编号文件
for i in $(seq 0 2 19); do
  fragmentation_commands+=("delete frag${i}")
done
fragmentation_commands+=("ls" "fdisk")

# 创建新文件填充空隙
for i in $(seq 20 29); do
  fragmentation_commands+=("create frag${i}")
  fragmentation_commands+=("write frag${i} new_payload_${i}")
done
fragmentation_commands+=("ls" "fdisk")

run_scenario "Fragmentation handling" "${fragmentation_commands[@]}"

# 测试场景：持久化验证（跨多次运行）
persistence_commands=(
  "format"
  "create persist1"
  "create persist2"
  "write persist1 persistent_data_1"
  "write persist2 persistent_data_2"
  "ls"
  "fdisk"
)

run_scenario "Persistence setup (phase 1)" "${persistence_commands[@]}"

# 第二阶段：不格式化，直接读取
verify_commands=(
  "ls"
  "read persist1"
  "read persist2"
  "stat persist1"
  "stat persist2"
  "fdisk"
)

run_scenario "Persistence verification (phase 2)" "${verify_commands[@]}"

# 测试场景：特殊字符文件名（合法范围内）
special_commands=(
  "format"
  "create test-file.txt"
  "create test_file_123"
  "create file.with.dots"
  "write test-file.txt hyphen_content"
  "write test_file_123 underscore_content"
  "write file.with.dots dots_content"
  "ls"
  "read test-file.txt"
  "read test_file_123"
  "read file.with.dots"
  "fdisk"
)

run_scenario "Special characters in filenames" "${special_commands[@]}"

# 最终总结
echo
echo "========================================"
echo "All test scenarios completed!"
echo "========================================"
echo
echo "Test summary:"
echo "  - Format and baseline operations"
echo "  - Mount persistence"
echo "  - Rename and reuse"
echo "  - Large file growth"
echo "  - Error handling guardrails"
echo "  - Bulk allocation and cleanup"
echo "  - Stress test (100 cycles)"
echo "  - Filename boundary tests"
echo "  - 50 concurrent files"
echo "  - Rename chain"
echo "  - Overwrite data"
echo "  - Maximum file size"
echo "  - Fragmentation handling"
echo "  - Persistence verification"
echo "  - Special characters"
echo
echo "Check the output above for any unexpected errors or failures."
