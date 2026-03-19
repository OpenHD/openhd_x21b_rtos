iperfw – 增强版网络带宽测试工具（RT-Thread）

1. 介绍
	iperfw 是对RT-Thread社区对经典third_party/netutils/iperf的轻量级重构，专为嵌入式场景优化：
	- 精准 UDP 丢包统计 – 32 位序号回绕保护、驱动超时与真实丢包分离
	- 标准 iperf2 报文格式 – 与 PC 端 iperf2 / JPerf 互通，无需额外工具
	- TCP 内核语义 – 仅记录系统调用成败，重传由协议栈透明处理
	- 多线程 / 多网卡 – 同时测试 ETH + WLAN，互不干扰
	- 资源占用小 – 代码 < 20 KB，RAM 需求 < 4 KB

2. 快速体验
	2.1 环境准备
		RTT4.1.1版本使能RT_NETUTILS_IPERFW后，重新编译开启iperfw模块.

	2.2 命令总览iperfw -h
		*支持扩展命令集
		Usage:
		 -iperfw [-s| -c host] [options]
		 -iperfw [-h| -v| -stop]

		Client/Server:
		 -b, bandwidth to send at in k|K|m|M (e.g. 100, 1M, 512K)
		 -i, <unit 1s> seconds between periodic bandwidth reports
		 -p, <5001 - 65535> server port to listen on/connect to
		 -w, TCP window size in bytes, or with k/K/m/M suffix
		 -u, use UDP instead of default TCP
		 -B, bind to <host>, specify bind IP address(ifconfig)

		Server specific:
		 -s, use Server mode instead of default Client

		Client specific:
		 -c, <remote ip>, run on client mode
		 -t, <unit 1s> iperfw running duration(default 10 secs)

		Others:
		 -v, print version information and quit
		 -h, print this message and quit
		 -stop, stop iperfw thread

	2.2 命令测试业务

		| 角色         | 命令示例                                         | 说明                     |
		|  -------   | -------------------------------------------- | --------------------   |
		| TCP 服务器 | `iperfw -s -p 5001`                             | 默认监听 5001              |
		| TCP 客户端 | `iperfw -c 192.168.1.100 -p 5001 -t 30`      | 跑 30 s，每秒报告      |
		| UDP 服务器 | `iperfw -u -s -p 5001`                          | 显示 lost/expected/(%) |
		| UDP 客户端 | `iperfw -u -c 192.168.1.100 -p 5001 -b 100M` | 100 Mbps 限速          |
		| 绑定网卡       | `iperfw -u -c 192.168.1.100 -B 192.168.2.55` | 指定本地 IP                |
		| 停止测试       | `iperfw -stop`                               | 结束所有实例                 |

3. 与 PC 端 iperf2 互通测试

	3.1 板卡做服务器（UDP）

		板端：msh />iperfw -u -s -p 5113 -B 192.168.1.179
		-------------------------------------------------------------------------
		SID 5 UDP Server listening on port 5113
		UDP buffer size 4 KByte
		[udps 5] local 192.168.1.179 port 5113 connected with 192.168.1.158 port 59840
		[thd ID]   Interval       Transfer       Bandwidth           Lost/Total Dgrams
		[udps 5]     1 sec        1111 KB        9098 kbits/s        0/779/(0.00%)
		...
		PC 端（标准 iperf2）：iperf -c 192.168.1.179 -u -p 5113 -b 10M -t 60
		-------------------------------------------------------------------------
		结果：
		带宽、丢包率两边数值 逐秒对齐
		序号回绕后依旧正数，无负值

	3.2 板卡做客户端（TCP）
		板端：msh />iperfw -c 192.168.1.100 -p 5001 -t 30
		-------------------------------------------------------------------------
		PC 端：iperf -s -p 5001
		-------------------------------------------------------------------------
		测试结束打印：
		[tcpc 6]   30-31 sec     384 KB       1000 kbits/s
		[tcpc 6]   Summary:     11264 KB      1001 kbits/s  0/0
		与 PC 端 Summary 带宽误差 < 1%

	4. 高级用法
		4.1 多实例并发
		每条命令即一个线程，可同时运行：
		msh />iperfw -u -s -p 5001 -B 192.168.0.55 &
		msh />iperfw -u -s -p 5002 -B 192.168.2.55 &
		msh />iperfw -u -c 224.0.0.1 -p 5002 -b 100M -t 300   # 组播灌包

	4.2 自定义缓冲区
		iperfw -w 64K -c 192.168.1.100 -p 5001   # TCP 窗口 64 KB

	4.3 RTT iperfw自动化
		板端：msh根据需求可以增加此功能，当前iperfw版本不支持

5. 性能与资源
	| 指标          | 典型值（CM33, 100 MHz）                  |
	| ---------     | ------------------------------           |
	| 代码大小      | ≈ 18 KB Flash                            |
	| RAM 运行      | ≈ 3.5 KB（含 4 KB UDP 缓存）             |
	| 单核 CPU 占用 | 90 Mbps UDP 时 ≈ 35 %                    |
	| 最大吞吐      | 仅受 MAC 能力限制（实测 GMAC > 90 Mbps） |

6. 常见问题（FAQ）
	Q1 为何与 PC iperf3 数值差异大？
	A：iperfw 遵循 iperf2 报文格式，请使用 PC 端 iperf 2.0.x 或 JPerf 2.0 进行互通。
	Q2 出现 -40724/-40321/(0.00%) 负值？
	A：请升级至 ≥ v1.2.0，已修复 32 位回绕打印错误。
	Q3 能同时测多张网卡吗？
	A：可以，每个实例加 -B <local_ip> 绑定不同接口即可。

7. 更新日志
	| 版本     | 日期      | 说明                            |
	| ------ | ------- | ----------------------------- |
	| v1.2.0 | 2025-09 | 首次发布，支持 TCP/UDP 全模式、精准丢包、回绕保护 |
	| v1.2.1 | 2025-10 | 增加多实例并发、组播发送、64 位回绕兼容         |

8. 反馈 & 贡献
	iperfw基于4.1.1开发，运行异常或者兼容问题，联系bo.zhang@rock-chips.com

Thank you.