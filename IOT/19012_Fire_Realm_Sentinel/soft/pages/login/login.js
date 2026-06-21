Page({
    data: {
      username: '',
      password: ''
    },
    
    bindUsername(e) {
      this.setData({ username: e.detail.value });
    },
    
    bindPassword(e) {
      this.setData({ password: e.detail.value });
    },
    
    login() {
      const { username, password } = this.data;
      
      // 简单验证
      if (!username || !password) {
        wx.showToast({ title: '请输入用户名和密码', icon: 'none' });
        return;
      }
      
      // 模拟验证（实际项目中应调用API）
      if (username === 'admin' && password === '123456') {
        wx.showToast({ title: '登录成功', icon: 'success' });
        setTimeout(() => {
        //   wx.switchTab({ url: '/pages/hydrantStatus/hydrantStatus' });
          wx.reLaunch({ url: '/pages/hydrantStatus/hydrantStatus' });
        }, 1500);
      } else {
        wx.showToast({ title: '用户名或密码错误', icon: 'none' });
      }
    }
  });