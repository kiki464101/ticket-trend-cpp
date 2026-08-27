#!/usr/bin/env bash
# 项目验证脚本（canonical test）：
#   干净构建(零警告) → ./build/analyze --verify 自检 → 产物检查
# 用法: bash scripts/verify.sh
set -u
cd "$(dirname "$0")/.." || exit 1
PASS=0; FAIL=0
ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
bad() { echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "== [1/3] 干净构建 + 零警告 =="
rm -rf build
cmake -B build > /tmp/verify_build.log 2>&1
CFG_RC=$?
cmake --build build >> /tmp/verify_build.log 2>&1
BLD_RC=$?
[ $CFG_RC -eq 0 ] && [ $BLD_RC -eq 0 ] \
    && ok "configure=$CFG_RC build=$BLD_RC 均成功" || bad "configure=$CFG_RC build=$BLD_RC"
[ -f build/analyze.exe ] && ok "analyze.exe 存在" || bad "analyze.exe 缺失"
if grep -qiE "warning|error" /tmp/verify_build.log; then
    bad "构建日志含 warning|error"; tail -12 /tmp/verify_build.log
else
    ok "零警告零错误"
fi

echo "== [2/3] canonical 自检 ./build/analyze --verify =="
./build/analyze --verify > /tmp/verify_self.log 2>&1
[ $? -eq 0 ] && ok "--verify exit=0" || bad "--verify exit=$?"
grep -q "SELF-TEST PASS" /tmp/verify_self.log \
    && ok "SELF-TEST PASS" || bad "SELF-TEST 异常"

echo "== [3/3] 产物检查 =="
for f in output/report.md output/daily.csv output/category.csv; do
    [ -s "$f" ] && ok "$f 存在" || bad "$f 缺失"
done

rm -f /tmp/verify_build.log /tmp/verify_self.log
echo
echo "===== 结果: PASS=$PASS FAIL=$FAIL ====="
[ "$FAIL" -eq 0 ]
