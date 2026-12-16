# 專案概述

Arete ORv3 PMM（PowerX Firmware）以 STM32H563ZIT6 為核心，負責電源監控模組的通訊及裝置管理。上游 RS485 連接控制器，下游 RS485 連接 PSU，獨立 USART2 用於 Daisy Chain。

目前採 C11、cooperative main loop、靜態配置；不是 OpenBMC 專案。產品目標包括 PSU/BBU 資料、Register Map、系統控制與故障管理；這些目標不代表已實作。

設計原則：分層、硬體抽象、明確 ownership、可離線測試、可追溯版本。正式協定依核准規格，不以示意封包代替。
