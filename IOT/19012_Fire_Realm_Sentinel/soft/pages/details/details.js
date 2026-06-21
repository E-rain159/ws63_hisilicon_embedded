Page({
    data: {
      currentHydrant: null,
      needsRepair: 0,
      Alert: "正常"
    },
    
    
    onLoad(options) {
        const id = parseInt(options.id);
        const app = getApp();
        const hydrant = app.globalData.hydrantList.find(item => item.id === id);
        
        if (hydrant) {
          this.setData({
            currentHydrant: hydrant,
            needsRepair: hydrant.status == "正常" ? 0 : 1,
            Alert: this.culculateAlert(hydrant)
          });
        }
      },
  
      deleteAll() {
          wx.showModal({
            title: '确认清空',
            content: '此操作将清空所有数据，包括维护记录和传感器历史数据，是否继续？',
            confirmText: '清空',
            confirmColor: '#d63031',
            success: (res) => {
              if (res.confirm) {
                this.performDataClearance();
              }
            }
          });
        },
        
      performDataClearance() {
          const app = getApp();
          
          // 1. 清空全局数据
          app.globalData.hydrantList = this.getInitialHydrantData();
          
          // 2. 清空本地存储
          wx.setStorageSync('hydrantList', null);
          wx.removeStorageSync('hydrantList');
          
          // 3. 重置当前页面数据
          if (this.data.currentHydrant) {
              const id = this.data.currentHydrant.id;
              const initialHydrant = this.getInitialHydrantData().find(item => item.id === id);
              
              if (initialHydrant) {
              this.setData({
                  currentHydrant: initialHydrant,
                  needsRepair: 0,
                  Alert: "正常"
              });
              }
          }
          
          // 4. 清空 hydrantStatus 页面的定时器
          const pages = getCurrentPages();
          for (let i = 0; i < pages.length; i++) {
              const page = pages[i];
              if (page.route === 'pages/hydrantStatus/hydrantStatus' && page.clearShadowInterval) {
                  page.clearShadowInterval();
              }
          }
          
          wx.showToast({
              title: '数据已清空',
              icon: 'success',
              duration: 2000
          });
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
    },

    navigateToChart(e) {
        const type = e.currentTarget.dataset.type;
        const id = this.data.currentHydrant.id;
        wx.navigateTo({
          url: `/pages/charts/charts?id=${id}&type=${type}`
        });
      },

    navigateToMaintenance() {
        const id = this.data.currentHydrant.id;
        wx.navigateTo({
          url: `/pages/maintenance/maintenance?id=${id}`
        });
      },

    culculateAlert: function(currentHydrant){
        if (currentHydrant.temperature === undefined || currentHydrant.humidity === undefined) {
            return "设备离线";
        }

        if (currentHydrant.temperature >= 34) {
            return "发生火灾";
        } else if (currentHydrant.humidity >= 90) {
            return "湿度过高，有漏水风险";
        } else if (currentHydrant.humidity <= 10) {
            return "湿度过低，有火灾可能";
        }else if (currentHydrant.pressure >= 500){
            return "水压过高";
        } else if (currentHydrant.pressure <= 10){
            return "水压过低";
        }else if (currentHydrant.angle_y >= 120 || currentHydrant.angle_x >= 30 || currentHydrant.angle_y <= 60 || currentHydrant.angle_x <= -30){
            return "倾斜角异常，有损坏风险"
        }else {
            return "正常";
        }
    }
  });