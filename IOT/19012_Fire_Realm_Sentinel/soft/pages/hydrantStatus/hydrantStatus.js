Page({
    data: {
      hydrantList: [
        {
          id: 1,
          name: "1号消防栓",
          status: "离线",
          temperature: "未检测",
          humidity: "未检测",
          pressure: "未检测",
          location: "A栋大楼东侧",
          updateTime: "等待数据"
        },
        // 其他消防栓初始化为离线状态
        {
          id: 2,
          name: "2号消防栓",
          status: "离线",
          temperature: "未检测",
          humidity: "未检测",
          pressure: "未检测",
          location: "B栋大楼北门",
          updateTime: "等待数据"
        },
        {
          id: 3,
          name: "3号消防栓",
          status: "离线",
          temperature: "未检测",
          humidity: "未检测",
          pressure: "未检测",
          location: "C栋大楼停车场",
          updateTime: "等待数据"
        },
        {
          id: 4,
          name: "4号消防栓",
          status: "离线",
          temperature: "未检测",
          humidity: "未检测",
          pressure: "未检测",
          location: "D栋大楼南侧",
          updateTime: "等待数据"
        }
      ],
      // 各消防栓对应的设备ID和影子API
      hydrantDevices: {
        1: {
          deviceId: "YOUR_DEVICE_ID_1",
          url: 'https://YOUR_IOTDA_APP_ENDPOINT/v5/iot/YOUR_PROJECT_ID/devices/YOUR_DEVICE_ID_1/shadow'
        },
        2: {
            deviceId: "YOUR_DEVICE_ID_2",
            url: 'https://YOUR_IOTDA_APP_ENDPOINT/v5/iot/YOUR_PROJECT_ID/devices/YOUR_DEVICE_ID_2/shadow'
        },
        3: {
            deviceId: "YOUR_DEVICE_ID_3",
            url: 'https://YOUR_IOTDA_APP_ENDPOINT/v5/iot/YOUR_PROJECT_ID/devices/YOUR_DEVICE_ID_3/shadow'
        },
        4: {
            deviceId: "YOUR_DEVICE_ID_4",
            url: 'https://YOUR_IOTDA_APP_ENDPOINT/v5/iot/YOUR_PROJECT_ID/devices/YOUR_DEVICE_ID_4/shadow'
        }
      }
    },
    
    navigateToDetails(e) {
      const id = e.currentTarget.dataset.id;
      wx.navigateTo({
        url: `/pages/details/details?id=${id}`
      });
    },
    
    // 获取token
    gettoken: function() {
        var that = this;
        wx.request({
            url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
            data: '{"auth":{"identity":{"methods":["password"],"password":{"user":{"name":"YOUR_IAM_USERNAME","password":"YOUR_IAM_PASSWORD","domain":{"name":"YOUR_IAM_DOMAIN"}}}},"scope":{"project":{"name":"cn-north-4"}}}}',
            method: 'POST',
            header: {'content-type': 'application/json'},
            success: function(res) {
                var token = res.header['X-Subject-Token'] || '';
                token = token.replaceAll("\"", "");
                wx.setStorageSync('token', token);
                that.setData({ result: "Token获取成功，开始获取设备影子..." });
                
                // Token获取成功后启动影子数据自动获取
                that.startAutoGetShadow();
            },
            fail: function() {
                console.log("获取token失败");
                that.setData({ result: "Token获取失败，请重试" });
            }
        });
    },

    // 启动自动获取影子数据
    startAutoGetShadow: function() {
        // 清除之前的定时器
        if (this.data.shadowInterval) {
            clearInterval(this.data.shadowInterval);
        }
        
        // 立即执行一次获取影子
        this.getAllShadows();
        
        // 设置定时器，每1秒获取一次
        const intervalId = setInterval(() => {
            this.getAllShadows();
        }, 1000);
        
        // 存储定时器ID
        this.setData({ shadowInterval: intervalId });
    },

    // 获取所有消防栓的影子数据
    getAllShadows: function() {
        const token = wx.getStorageSync('token');
        const hydrantList = this.data.hydrantList;
        
        if (!token) {
            console.log("未找到token，请先获取token");
            this.setData({ result: "请先获取Token" });
            return;
        }
        
        // 创建更新后的列表副本
        const updatedList = [...hydrantList];
        let updateCount = 0;
        const totalCount = updatedList.length;
        
        // 遍历所有消防栓
        updatedList.forEach((hydrant, index) => {
            const deviceInfo = this.data.hydrantDevices[hydrant.id];
            
            if (!deviceInfo) {
                console.error(`未找到消防栓${hydrant.id}的设备信息`);
                return;
            }
            
            wx.request({
                url: deviceInfo.url,
                method: 'GET',
                header: {'content-type': 'application/json', 'X-Auth-Token': token},
                success: (res) => {
                    const app = getApp();
                    updateCount++;
                    if (res.data && res.data?.shadow && res.data?.shadow[0]?.reported && res.data?.shadow[0]?.reported?.properties) {
                        const reported = res.data.shadow[0].reported;
                        const properties = reported.properties || {};

                        let currentMaintenanceRecords = hydrant.maintenanceRecords || [];

                        const globalHydrant = app.globalData.hydrantList.find(item => item.id === hydrant.id);
                    
                        if (globalHydrant?.maintenanceRecords) {
                            currentMaintenanceRecords = [...globalHydrant.maintenanceRecords];
                        }

                        if (properties.nfc !== undefined && properties.nfc !== hydrant.init_nfc) {
                            if (currentMaintenanceRecords.length > 0) {
                                const updatedRecords = [...currentMaintenanceRecords];
                                updatedRecords[0] = {
                                    ...updatedRecords[0],
                                    status: "已完成"
                                };
                                hydrant.init_nfc = properties.nfc;
                                currentMaintenanceRecords = updatedRecords;
                            }
                        }       

                        // 更新消防栓数据
                        updatedList[index] = {
                            ...hydrant,
                            temperature: properties.temperature !== undefined ? this.formatToTwoDecimals(properties.temperature) : "未检测",
                            humidity: properties.humidity !== undefined ? this.formatToTwoDecimals(properties.humidity) : "未检测",
                            pressure: properties.pressure !== undefined ? this.formatToTwoDecimals(properties.pressure) : "未检测",
                            angle_x: properties.angle_x !== undefined ? this.formatToTwoDecimals(properties.angle_x) : "未检测",
                            angle_y: properties.angle_y !== undefined ? this.formatToTwoDecimals(properties.angle_y) : "未检测",
                            updateTime: this.calculateTime(reported.event_time),
                            status: this.calculateStatus(properties.temperature, properties.humidity, properties.pressure, properties.angle_x, properties.angle_y),
                            maintenanceRecords: currentMaintenanceRecords
                        };
                        const formattedData = {
                            temperature: properties.temperature !== undefined ? 
                                         this.formatToTwoDecimals(properties.temperature) : "未检测",
                            humidity: properties.humidity !== undefined ? 
                                     this.formatToTwoDecimals(properties.humidity) : "未检测",
                            pressure: properties.pressure !== undefined ? 
                                     this.formatToTwoDecimals(properties.pressure) : "未检测",
                            angle_x: properties.angle_x !== undefined ? 
                                    this.formatToTwoDecimals(properties.angle_x) : "未检测",
                            angle_y: properties.angle_y !== undefined ? 
                                    this.formatToTwoDecimals(properties.angle_y) : "未检测",
                            updateTime: this.calculateTime(reported.event_time),
                            status: this.calculateStatus(properties.temperature, properties.humidity, 
                                                       properties.pressure, properties.angle_x, properties.angle_y)
                          };
                          // 格式化时间字符串（用于比较）
                    const currentTime = reported.event_time;
                    
                    // 检查是否有历史记录
                    const history = hydrant.history || [];
                    
                    // 只有当新数据的时间与上一条不同时才添加
                    if (history.length === 0 || 
                        history[history.length - 1].rawTime !== currentTime) {
                          // 添加历史记录
                          const historyItem = {
                            time: this.formatTimeForChart(reported.event_time),
                            rawTime: currentTime,
                            temperature: this.formatToTwoDecimals(properties.temperature) || 0,
                            humidity: this.formatToTwoDecimals(properties.humidity) || 0,
                            pressure: this.formatToTwoDecimals(properties.pressure) || 0,
                            angle_x: this.formatToTwoDecimals(properties.angle_x) || 0,
                            angle_y: this.formatToTwoDecimals(properties.angle_y) || 0
                          };
                          
                          history.push(historyItem);
                          
                          // 保留最近100条数据
                          if (history.length > 1000) {
                            history.shift();
                          }
                          
                          updatedList[index] = {
                            ...hydrant,
                            ...formattedData,
                            history: history,
                            maintenanceRecords: currentMaintenanceRecords
                          };
                        }
                    } else {
                        updatedList[index] = {
                            ...hydrant,
                            status: "离线",
                            temperature: "未检测",
                            humidity: "未检测",
                            pressure: "未检测",
                            updateTime: "待检测",
                        };
                    }
                    
                    // 所有请求完成后更新UI
                    if (updateCount === totalCount) {
                        this.setData({ hydrantList: updatedList });
                    }
                    wx.setStorageSync('hydrantList', updatedList);
                    app.globalData.hydrantList = updatedList;
                },
                fail: () => {
                    updateCount++;
                    // 请求失败，设置离线状态
                    updatedList[index] = {
                        ...hydrant,
                        status: "离线",
                        temperature: "未检测",
                        humidity: "未检测",
                        pressure: "未检测",
                        updateTime: "待检测"
                    };
                    
                    // 所有请求完成后更新UI
                    if (updateCount === totalCount) {
                        this.setData({ hydrantList: updatedList });
                    }
                }
            });
        });
    },

    // 计算消防栓状态
    calculateStatus: function(temperature, humidity, pressure, angle_x, angle_y) {
        if (temperature === undefined || humidity === undefined) {
            return "离线";
        } else if (temperature >= 34) {
            return "火灾";
        } else if (angle_y >= 120 || angle_x >= 30 || angle_y <= 60 || angle_x <= -30 || pressure <= 10 || pressure >= 500 || humidity <= 10 || humidity >= 90) {
            return "异常";
        } else {
            return "正常";
        }
    },    

    calculateTime: function(timestamp){
         // 1. 解析时间戳字符串
        const year = parseInt(timestamp.substring(0, 4));
        const month = parseInt(timestamp.substring(4, 6)) - 1; // 月份0-11
        const day = parseInt(timestamp.substring(6, 8));
        const hour = parseInt(timestamp.substring(9, 11));
        const minute = parseInt(timestamp.substring(11, 13));
        const second = parseInt(timestamp.substring(13, 15));
        
        // 2. 创建UTC时间对象
        const utcDate = new Date(Date.UTC(year, month, day, hour, minute, second));
        
        // 3. 转换为北京时间 (UTC+8)
        const beijingDate = new Date(utcDate.getTime() + 8 * 3600 * 1000);
        
        // 4. 获取时间组件（自动处理进位）
        const bjYear = beijingDate.getUTCFullYear();
        const bjMonth = beijingDate.getUTCMonth() + 1; // 月份转1-12
        const bjDay = beijingDate.getUTCDate();
        const bjHour = beijingDate.getUTCHours();
        const bjMinute = beijingDate.getUTCMinutes();
        const bjSecond = beijingDate.getUTCSeconds();
        
        // 5. 格式化为中文字符串
        return `${bjYear}年${bjMonth}月${bjDay}日${bjHour}时${bjMinute}分${bjSecond}秒`;
    },

    formatToTwoDecimals: function(value) {
        const adjusted = value * 100;
        return Math.round(adjusted) / 100;
      },

    formatTimeForChart(timestamp) {
        if (!timestamp) return '';
        // 提取时分秒
        const hour = ((parseInt(timestamp.substring(9, 11)) + 8) % 24).toString();
        const minute = timestamp.substring(11, 13);
        const second = timestamp.substring(13, 15);
        return `${hour}:${minute}:${second}`;
      },
      

    onLoad() {
    const app = getApp();
    
    if (!app.globalData.hydrantList || app.globalData.hydrantList.length === 0) {
        app.globalData.hydrantList = this.getInitialHydrantData();
      }

    if (app.globalData.hydrantList && app.globalData.hydrantList.length > 0) {
        this.setData({
        hydrantList: app.globalData.hydrantList
        });
    }
    
    // 然后获取token
    this.gettoken();
    },
      
    onShow() {
        // 确保影子数据获取已启动
        this.startAutoGetShadow();
    },
      
    onUnload() {
        // 页面卸载时清除定时器
        if (this.data.shadowInterval) {
            this.clearShadowInterval();
        }
    },

    clearShadowInterval() {
        if (this.data.shadowInterval) {
            clearInterval(this.data.shadowInterval);
            this.setData({ shadowInterval: null });
        }
    },

    getInitialHydrantData() {
        return [
          {
            id: 1,
            name: "1号消防栓",
            status: "离线",
            temperature: "未检测",
            humidity: "未检测",
            pressure: "未检测",
            angle_x: "未检测",
            angle_y: "未检测",
            location: "A栋大楼东侧",
            updateTime: "等待数据",
            maintenanceRecords: [],
            lastMaintenanceTime: "2023-05-15"
          },
          {
            id: 2,
            name: "2号消防栓",
            status: "离线",
            temperature: "未检测",
            humidity: "未检测",
            pressure: "未检测",
            angle_x: "未检测",
            angle_y: "未检测",
            location: "B栋大楼北门",
            updateTime: "等待数据",
            maintenanceRecords: [],
            lastMaintenanceTime: "2023-05-15"
          },
          {
            id: 3,
            name: "3号消防栓",
            status: "离线",
            temperature: "未检测",
            humidity: "未检测",
            pressure: "未检测",
            angle_x: "未检测",
            angle_y: "未检测",
            location: "C栋大楼停车场",
            updateTime: "等待数据",
            maintenanceRecords: [],
            lastMaintenanceTime: "2023-05-15"
          },
          {
            id: 4,
            name: "4号消防栓",
            status: "离线",
            temperature: "未检测",
            humidity: "未检测",
            pressure: "未检测",
            angle_x: "未检测",
            angle_y: "未检测",
            location: "D栋大楼南侧",
            updateTime: "等待数据",
            maintenanceRecords: [],
            lastMaintenanceTime: "2023-05-15"
          }
        ];
      }
});
