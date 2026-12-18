# Spec Delta

## MODIFIED Requirements

### Requirement: Buffer 生命周期

Buffer MUST 由创建它的 Device 拥有后端关联。Buffer wrapper 失效后不得接受新的映射、上传或命令引用。由有效资源视图持有的底层记录 MUST 保持到最后一个持有者释放。

#### Scenario: 销毁 Buffer
- **WHEN** 有效 Buffer 被销毁
- **THEN** wrapper 的后续操作返回 InvalidHandle，后端内存和 Buffer handle 在最后一个有效持有者释放时销毁一次

#### Scenario: 由视图保留 Buffer
- **WHEN** Constant View 持有 Buffer 且应用释放 Buffer wrapper
- **THEN** 视图仍有效，并在使用完成和最后一个引用释放后回收底层记录
