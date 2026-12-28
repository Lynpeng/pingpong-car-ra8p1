/**
 ***************************************************************************************************
 * 实验简介
 * 实验名称：OV5640 实验
 * 实验平台:正点原子 ATK-DNRA8P1开发板
 * 实验目的：学习CEU驱动

 ***************************************************************************************************
 * 硬件资源及引脚分配
 * 1，RGBLCD（4.3寸RGBLCD）
 	LCD_DATA0_B		-	P914
 	LCD_DATA1_B 	- 	P915
 	LCD_DATA2_B 	- 	P903
 	LCD_DATA3_B 	- 	P902
 	LCD_DATA4_B 	- 	P910
 	LCD_DATA5_B 	- 	P911
 	LCD_DATA6_B 	- 	P912
 	LCD_DATA7_B 	- 	P913
 	LCD_DATA8_B 	- 	P904
 	LCD_DATA9_B 	- 	P207
 	LCD_DATA10_B 	- 	PB07
 	LCD_DATA11_B 	- 	PB06
 	LCD_DATA12_B 	- 	PB05
 	LCD_DATA13_B 	- 	PB01
 	LCD_DATA14_B 	- 	PB04
 	LCD_DATA15_B 	- 	PB03
 	LCD_RST 		- 	P412
	LCD_BL 			- 	P411
	LCD_CLK_B 		- 	P515
	LCD_TCON3_B 	- 	P513
	LCD_TCON0_B 	- 	P806
	LCD_TCON1_B 	- 	P805
 * 2，SDRAM
 	SDRAM_DQ0 		- 	P302
 	SDRAM_DQ1 		- 	P301
 	SDRAM_DQ2 		- 	P300
 	SDRAM_DQ3 		- 	P112
 	SDRAM_DQ4 		- 	P113
 	SDRAM_DQ5 		- 	P114
 	SDRAM_DQ6 		- 	P115
 	SDRAM_DQ7 		- 	P609
 	SDRAM_DQ8 		- 	PA11
 	SDRAM_DQ9 		- 	PA12
 	SDRAM_DQ10 		- 	PA13
 	SDRAM_DQ11 		- 	PA14
 	SDRAM_DQ12 		- 	P610
 	SDRAM_DQ13 		- 	P611
 	SDRAM_DQ14 		- 	P612
 	SDRAM_DQ15 		- 	P613
 	SDRAM_A0 		- 	PA04
 	SDRAM_A1 		- 	PA03
 	SDRAM_A2 		- 	PA02
 	SDRAM_A3 		- 	PA01
 	SDRAM_A4 		- 	PA00
 	SDRAM_A5 		- 	P503
 	SDRAM_A6 		- 	P504
 	SDRAM_A7 		- 	P505
 	SDRAM_A8 		- 	P506
 	SDRAM_A9 		- 	P507
 	SDRAM_A10 		- 	P508
 	SDRAM_A11 		- 	P509
 	SDRAM_A12 		- 	P510
 	SDRAM_BA0 		- 	P608
 	SDRAM_BA1 		- 	PD00
 	SDRAM_RAS 		- 	PA10
 	SDRAM_CAS 		- 	PA09
 	SDRAM_WE 		- 	PA08
 	SDRAM_CS 		- 	P813
 	SDRAM_LDQM 		- 	P614
 	SDRAM_UDQM 		- 	PA05
 	SDRAM_CLK 		- 	PA15
 	SDRAM_CKE 		- 	PA06
 * 3，OV5640
 	SCL0_B 			- 	P602
 	SDA0_B 			- 	P603
	DVP_RST			- 	P303
	XCLK_IN			- 	P723
	DVP_PWDN		- 	P308
	VIO_VD 			- 	P708
	VIO_HD 			- 	P415
	VIO_D0 			- 	P400
	VIO_D1 			- 	P401
	VIO_D2 			- 	P405
	VIO_D3 			- 	P406
	VIO_D4 			- 	P700
	VIO_D5 			- 	P701
	VIO_D6 			- 	P702
	VIO_D7 			- 	P703

 ***************************************************************************************************
 * 实验现象
 * 实时获取OV5640摄像头模块图像，并且在RGBLCD显示屏上显示图像。

 ***************************************************************************************************
 * 注意事项
 * 无

 ***********************************************************************************************************
 * 公司名称：广州市星翼电子科技有限公司（正点原子）
 * 电话号码：020-38271790
 * 传真号码：020-36773971
 * 公司网址：www.alientek.com
 * 购买地址：zhengdianyuanzi.tmall.com
 * 技术论坛：http://www.openedv.com/forum.php
 * 最新资料：www.openedv.com/docs/index.html
 *
 * 在线视频：www.yuanzige.com
 * B 站视频：space.bilibili.com/394620890
 * 公 众 号：mp.weixin.qq.com/s/y--mG3qQT8gop0VRuER9bw
 * 抖    音：douyin.com/user/MS4wLjABAAAAi5E95JUBpqsW5kgMEaagtIITIl15hAJvMO8vQMV1tT6PEsw-V5HbkNLlLMkFf1Bd
 ***********************************************************************************************************
 */