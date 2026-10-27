# 坐标系统与相机约定

本项目采用右手系世界坐标，并使用 OpenCV/COLMAP 相机坐标约定。本文中的命名是项目 API 的一部分，代码、元数据和数据导出应保持一致。

## 世界坐标

| 坐标轴 | 方向 |
| --- | --- |
| `+X_world` | 向右 |
| `+Y_world` | 向上 |
| `+Z_world` | 指向默认相机；默认相机沿 `-Z_world` 观察 |

世界坐标满足右手系：

```text
X_world × Y_world = Z_world
```

世界坐标轴与相机坐标轴相互独立。COLMAP 不要求特定的世界坐标朝向，本项目保持 `+Y_world` 向上，便于场景编辑以及与 glTF 模型交换数据。

## 相机坐标

相机坐标遵循 OpenCV 和 COLMAP 约定：

| 坐标轴 | 方向 |
| --- | --- |
| `+X_camera` | 向右 |
| `+Y_camera` | 向下 |
| `+Z_camera` | 向前 |

所有相机位姿均使用世界坐标到相机坐标的变换：

```text
X_camera = R_world_to_camera * X_world + t_world_to_camera
```

## 相机内参

内参矩阵：

```text
K = [ fx  s  cx ]
    [  0  fy cy ]
    [  0   0  1 ]
```

图像像素坐标原点位于左上角：

| 坐标轴 | 方向 |
| --- | --- |
| `u` | 向右 |
| `v` | 向下 |

像素 `(x, y)` 的中心坐标为 `(x + 0.5, y + 0.5)`。

射线生成、投影、元数据输出和视觉真值渲染必须使用同一种像素中心约定。

对于相机空间中的点 `(X_c, Y_c, Z_c)`，且 `Z_c > 0`：

投影矩阵为：

```text
P = K * [R_world_to_camera | t_world_to_camera]
```
