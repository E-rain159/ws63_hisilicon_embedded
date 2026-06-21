import * as echarts from '../../ec-canvas/echarts';

Page({
  data: {
    ec: {
      onInit: function(canvas, width, height, dpr) {
        const chart = echarts.init(canvas, null, {
          width: width,
          height: height,
          devicePixelRatio: dpr
        });
        canvas.setChart(chart);
        
        const app = getApp();
        const hydrantId = parseInt(wx.getStorageSync('currentHydrantId'));
        const hydrant = app.globalData.hydrantList.find(item => item.id === hydrantId);
        const chartType = wx.getStorageSync('chartType');
        
        if (!hydrant || !hydrant.history) {
          console.error('Hydrant data not found');
          return chart;
        }
        
        let title = '', dataKey = '', unit = '';
        let color = '#1a73e8'; // 默认蓝色
        
        switch(chartType) {
          case 'temperature':
            title = '温度变化';
            dataKey = 'temperature';
            unit = '°C';
            color = '#ff6b6b'; // 红色
            break;
          case 'humidity':
            title = '湿度变化';
            dataKey = 'humidity';
            unit = '%';
            color = '#4d96ff'; // 蓝色
            break;
          case 'pressure':
            title = '水压变化';
            dataKey = 'pressure';
            unit = 'MPa';
            color = '#6bcb77'; // 绿色
            break;
          case 'angle_x':
            title = 'X角度变化';
            dataKey = 'angle_x';
            unit = '°';
            color = '#ffd93d'; // 黄色
            break;
          case 'angle_y':
            title = 'Y角度变化';
            dataKey = 'angle_y';
            unit = '°';
            color = '#9c51e0'; // 紫色
            break;
        }
        
        // 提取数据
        const times = hydrant.history.map(item => item.time);
        const values = hydrant.history.map(item => item[dataKey]);
        
        // 计算数据范围，使图表更美观
        const minValue = Math.min(...values);
        const maxValue = Math.max(...values);
        const range = maxValue - minValue;
        
        const option = {
          backgroundColor: '#ffffff',
          title: {
            text: `${hydrant.name} - ${title}`,
            left: 'center',
            textStyle: {
              color: '#333',
              fontSize: 16,
              fontWeight: 'normal'
            },
            top: 10
          },
          tooltip: {
            trigger: 'axis',
            formatter: function(params) {
              return `${params[0].name}<br/>${params[0].value}${unit}`;
            },
            backgroundColor: 'rgba(50,50,50,0.7)',
            borderColor: '#333',
            textStyle: {
              color: '#fff'
            }
          },
          grid: {
            left: '10%',
            right: '10%',
            bottom: '15%',
            top: '20%',
            containLabel: true
          },
          xAxis: {
            type: 'category',
            data: times,
            axisLine: {
              lineStyle: {
                color: '#ccc'
              }
            },
            axisLabel: {
              color: '#666',
              interval: function(index) {
                return index % Math.ceil(times.length / 5) === 0;
              },
              rotate: 30,
              formatter: function(value) {
                // 只显示时分秒
                return value.split(':').slice(0,3).join(':');
              }
            }
          },
          yAxis: {
            type: 'value',
            name: unit,
            nameTextStyle: {
              color: '#666'
            },
            min: minValue - range * 0.1,
            max: maxValue + range * 0.1,
            axisLine: {
              lineStyle: {
                color: '#ccc'
              }
            },
            axisLabel: {
              color: '#666'
            },
            splitLine: {
              lineStyle: {
                color: '#f0f0f0',
                type: 'dashed'
              }
            }
          },
          series: [{
            data: values,
            type: 'line',
            smooth: true,
            symbol: 'emptyCircle',
            symbolSize: 8,
            itemStyle: {
              color: color
            },
            lineStyle: {
              width: 3
            },
            areaStyle: {
              color: new echarts.graphic.LinearGradient(0, 0, 0, 1, [
                { offset: 0, color: `${color}33` }, // 带透明度
                { offset: 1, color: `${color}0d` }  // 更透明
              ])
            }
          }]
        };
        
        chart.setOption(option);
        return chart;
      }
    }
  },

  onLoad(options) {
    wx.setStorageSync('currentHydrantId', options.id);
    wx.setStorageSync('chartType', options.type);
  },
  
  onUnload() {
    wx.removeStorageSync('currentHydrantId');
    wx.removeStorageSync('chartType');
  },
  
  // 返回上一页
  goBack() {
    wx.navigateBack();
  }
});