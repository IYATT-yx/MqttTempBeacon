# MqttTempBeacon - MQTT 温度信标

![alt text](docs/image1.png)  
![alt text](docs/image4.png)  
本项目使用 ESP32 + DS18B20 采集温度上报到 MQTT 服务器，支持多个 DS18B20 连接。如上图示接入了 2 个传感器。  

我前段时间买了小米水暖毯，米家默认的睡眠模式支持设置的温度曲线最高温度仅 40℃，在我这里 10 摄氏度的室温下，实际床铺温度就比较低了。我就考虑自己做个温度计上报到 Home Assistant，通过 Home Assistant 来控制水暖毯温度。  

## 接线

正对 DS18B20 丝印时，左为 GND，右为 VDD，中为 DQ。  
![alt text](docs/image2.png)  

DS18B20 GND -> ESP32 GND  
DS18B20 VDD -> ESP32 3V3  
DS18B20 DQ -> ESP32 IO4  
DS18B20 DQ -> 4.7KΩ 电阻 -> ESP32 3V3  

可以并接多个 DS18B20，只需要接一个 4.7kΩ 的电阻，我这里就是测试就是接了 2 个。  
我自己用就接得很粗鄙，DS18B20 插杜邦线母座里，用透明胶带固定一下。  
2 个 DS18B20 并在一起插到一块小面包板上，再统一接1个电阻在 DQ 和 VDD 之间。  
![alt text](docs/image3.png)  

我这里使用的 ESP32-C3-DevKitM-1  
![alt text](docs/image7.png)

## 配置信息

![alt text](docs/image5.png)  
将项目下的 `AppConfig.example.hpp` 重命名为 `AppConfig.hpp`，修改里面的配置信息。  
注意一般的 ESP32 只支持 2.4GHz WiFi，MQTT 服务器端口一般默认是 1883。 我这里 Home Assistant 和 MQTT Broker 都部署在树莓派上，地址就是 `raspberrypi.local`。   
![alt text](docs/image6.png)  

## 软件平台

* PlatformIO
* pioarduino

## 许可证

本项目采用 [MIT 许可证](./LICENSE) 进行许可。