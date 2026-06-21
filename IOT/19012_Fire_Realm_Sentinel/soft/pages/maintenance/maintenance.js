Page({
    data: {
      hydrantId: null,
      hydrantName: '',
      records: [],
      showForm: false,
      newRecord: {
        staff: '',
        content: '',
        date: '',
        status: '待处理'
      }
    },
  
    onLoad(options) {
        const id = parseInt(options.id);
        this.setData({ hydrantId: id });  
  
        // 立即尝试加载数据
        this.loadHydrantData();
        
        // 添加定时器确保数据加载
        this.dataRetryTimer = setInterval(() => {
            if (!this.data.records || this.data.records.length === 0) {
            this.loadHydrantData();
            } else {
            clearInterval(this.dataRetryTimer);
            }
        }, 100);
      },
      
    onShow() {
        this.loadHydrantData();
    },
    
    onUnload() {
        // 清除定时器
        if (this.dataRetryTimer) {
          clearInterval(this.dataRetryTimer);
        }
    },

    loadHydrantData() {
        const app = getApp();
        const id = this.data.hydrantId;
        
        // 优先从全局数据获取
        let hydrantList = app.globalData.hydrantList || [];
        
        // 全局数据为空时尝试从本地存储加载
        if (hydrantList.length === 0) {
            hydrantList = wx.getStorageSync('hydrantList') || [];
            app.globalData.hydrantList = hydrantList;
        }
        
        const hydrant = hydrantList.find(item => item.id === id);
        
        if (hydrant) {
            // 确保维护记录数组存在
            const records = hydrant.maintenanceRecords || [];
            this.setData({
                hydrantName: hydrant.name,
                records: records
            });
        }
    },
      
  
    goBack() {
      wx.navigateBack();
    },
  
    showAddForm() {
      this.setData({
        showForm: true,
        newRecord: {
          staff: '',
          content: '',
          date: '',
          status: '待处理'
        }
      });
    },
  
    hideAddForm() {
      this.setData({ showForm: false });
    },
  
    bindStaff(e) {
      this.setData({
        'newRecord.staff': e.detail.value
      });
    },
  
    bindContent(e) {
      this.setData({
        'newRecord.content': e.detail.value
      });
    },
  
    bindDate(e) {
      this.setData({
        'newRecord.date': e.detail.value
      });
    },
  
    addRecord() {
      const { staff, content, date, status } = this.data.newRecord;
      
      if (!staff || !content || !date) {
        wx.showToast({ title: '请填写完整信息', icon: 'none' });
        return;
      }
      
      const app = getApp();
      const hydrantList = app.globalData.hydrantList;
      const hydrantIndex = hydrantList.findIndex(item => item.id === this.data.hydrantId);
      
      if (hydrantIndex !== -1) {
        const newRecord = {
          id: Date.now(),
          staff,
          content,
          date,
          status,
          createTime: this.formatTime(new Date())
        };
        
        // 更新全局数据
        if (!hydrantList[hydrantIndex].maintenanceRecords) {
          hydrantList[hydrantIndex].maintenanceRecords = [];
        }
        
        hydrantList[hydrantIndex].maintenanceRecords.unshift(newRecord);
        app.globalData.hydrantList = hydrantList;
        
        // 更新当前页面数据
        this.setData({
          records: hydrantList[hydrantIndex].maintenanceRecords,
          showForm: false
        });
        
        wx.showToast({ title: '添加成功', icon: 'success' });

        // 更新全局数据后，同时更新本地数据
        this.setData({
            records: hydrantList[hydrantIndex].maintenanceRecords,
            showForm: false
        });
        wx.setStorageSync('hydrantList', hydrantList);
      }
    },
    
    formatTime(date) {
      const year = date.getFullYear();
      const month = (date.getMonth() + 1).toString().padStart(2, '0');
      const day = date.getDate().toString().padStart(2, '0');
      const hour = date.getHours().toString().padStart(2, '0');
      const minute = date.getMinutes().toString().padStart(2, '0');
      
      return `${year}-${month}-${day} ${hour}:${minute}`;
    }
    
  });