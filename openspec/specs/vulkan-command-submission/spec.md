# vulkan-command-submission Specification

## Purpose

为 RHI 提供可验证的命令记录、队列提交、Fence 和 Semaphore 行为，并在 Vulkan Backend 中实现最小 GPU 工作提交流程。

## Requirements

### Requirement: Command List 状态机
Command List MUST 只允许按 Reset、Begin、Record、End、Submit 的合法顺序转换状态。

#### Scenario: 合法记录流程
- **WHEN** 调用方依次 Reset、Begin、记录命令并 End
- **THEN** Command List 进入可提交状态

#### Scenario: 非法重复 Begin
- **WHEN** 已处于记录状态的 Command List 再次 Begin
- **THEN** 操作返回 InvalidState 且不调用后端 Begin

### Requirement: Queue Submit
Graphics Queue SHALL 提交已结束的 Command List，并支持等待 Semaphore、信号 Semaphore 和完成 Fence。

#### Scenario: 提交单个 Command List
- **WHEN** 调用方提交一个可提交 Command List 和有效同步对象
- **THEN** Queue 接受工作且 Fence 最终变为 signaled

#### Scenario: 提交未结束命令
- **WHEN** Command List 仍处于记录状态
- **THEN** Queue Submit 返回 InvalidState 且不提交 GPU 工作

### Requirement: Fence 等待与重置
Fence MUST 支持带超时等待、状态查询和显式重置，并区分 Success 与 Timeout。

#### Scenario: 等待已完成 Fence
- **WHEN** Fence 已被提交工作信号
- **THEN** Wait 在超时前返回 Success

#### Scenario: 等待超时
- **WHEN** Fence 在指定时间内未被信号
- **THEN** Wait 返回 Timeout 且 Fence 保持有效

### Requirement: 安全资源回收
Command Pool、Command List 和同步对象 MUST 在仍被 GPU 使用时拒绝销毁或由拥有者延迟回收。

#### Scenario: 已提交命令尚未完成
- **WHEN** 调用方请求回收关联未完成 Fence 的 Command List
- **THEN** 后端延迟回收或返回 ResourceInUse，而不是立即释放原生对象
