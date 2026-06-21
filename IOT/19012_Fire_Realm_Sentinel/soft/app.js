App({
    globalData: {
    },
  
  onLaunch() {
    // 尝试从存储加载数据
    const storedList = wx.getStorageSync('hydrantList');
    if (storedList) {
      this.globalData.hydrantList = storedList;
    }else{
        this.globalData.hydrantList = this.getInitialHydrantData();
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
  },
  // 新增：当小程序切换到后台时保存数据
  onHide() {
    wx.setStorageSync('hydrantList', this.globalData.hydrantList);
  }
});
