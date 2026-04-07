<template>
  <view style="height: 400px; background-color: #F9FAFB; position: relative; border-radius: 16px; display: flex; align-items: center; justify-content: center;">
    <!-- Windmill Visualization -->
    <view :style="windmillContainerStyle">
      <!-- Tower Base -->
      <view style="width: 40px; height: 210px; background-color: #D1D5DB; border: 2px solid #6B7280; position: absolute; bottom: 0; left: 125px; clip-path: polygon(25% 0, 75% 0, 100% 100%, 0% 100%); border-bottom-left-radius: 5px; border-bottom-right-radius: 5px;"></view>
      
      <!-- Rotating Blades with Lights -->
      <view :style="bladeStyle">
        <!-- Blade 1 with Image -->
        <view style="position: absolute; top: 0; left: 0;">
          <!-- Blade Image -->
          <image src="../static/wind.png" style="width: 150px; height: 30px; position: absolute; top: 0; left: 7px;" />
          <!-- Blade Light Strip -->
          <view :style="lightStripStyle"></view>
        </view>
        
        <!-- Blade 2 with Image -->
        <view style="position: absolute; top: 0; left: 0; transform: rotate(120deg); transform-origin: 0 0;">
          <!-- Blade Image -->
          <image src="../static/wind.png" style="width: 150px; height: 30px; position: absolute; top: 0; left: 7px;" />
          <!-- Blade Light Strip -->
          <view :style="lightStripStyle"></view>
        </view>
        
        <!-- Blade 3 with Image -->
        <view style="position: absolute; top: 0; left: 0; transform: rotate(240deg); transform-origin: 0 0;">
          <!-- Blade Image -->
          <image src="../static/wind.png" style="width: 150px; height: 30px; position: absolute; top: 0; left: 7px;" />
          <!-- Blade Light Strip -->
          <view :style="lightStripStyle"></view>
        </view>
        
        <!-- Center Hub -->
        <view style="width: 24px; height: 24px; background-color: #6B7280; border-radius: 50%; position: absolute; top: -12px; left: -12px; box-shadow: 0 2px 4px rgba(0, 0, 0, 0.2);"></view>
        <!-- Hub Center -->
        <view style="width: 8px; height: 8px; background-color: #374151; border-radius: 50%; position: absolute; top: -4px; left: -4px;"></view>
      </view>
    </view>
  </view>
</template>

<script>
export default {
  props: {
    windmillOn: {
      type: Boolean,
      default: true
    },
    speed: {
      type: Number,
      default: 3
    },
    direction: {
      type: String,
      default: 'cw',
      validator: (value) => ['cw', 'ccw'].includes(value)
    },
    lightOn: {
      type: Boolean,
      default: true
    },
    brightness: {
      type: Number,
      default: 75
    }
  },
  data() {
    return {
      rotation: 0,
      animationTimer: null
    };
  },
  computed: {
    rotationSpeed() {
      return this.speed / 0.3;
    },
    
    ledOpacity() {
      const mappedBrightness = this.lightOn ? Math.max(0, ((this.brightness / 100) * 60) + 40) : 0;
      return this.lightOn ? 0.3 + (mappedBrightness / 100) * 0.7 : 0.1;
    },
    
    lightColor() {
      const mappedBrightness = this.lightOn ? Math.max(0, ((this.brightness / 100) * 60) + 40) : 0;
      return this.lightOn ? 'rgba(253, 184, 19, ' + (mappedBrightness / 100) + ')' : 'rgba(50, 50, 50, 0.1)';
    },
    
    windmillContainerStyle() {
      return {
        width: '300px',
        height: '400px',
        position: 'relative'
      };
    },
    
    bladeStyle() {
      return {
        position: 'absolute',
        top: '190px',
        left: '147px',
        transformOrigin: '0 0',
        transform: 'rotate(' + this.rotation + 'deg)',
        transition: 'transform 0.1s linear'
      };
    },
    
    lightStripStyle() {
      const mappedBrightness = this.lightOn ? Math.max(0, ((this.brightness / 100) * 60) + 40) : 0;
      const shadowIntensity = this.lightOn ? mappedBrightness / 5 : 0;
      const shadowBlur = Math.max(20, shadowIntensity);
      
      return {
        width: '80px',
        height: '7px',
        borderRadius: '4px',
        position: 'absolute',
        top: '5px',
        left: '35px',
        backgroundColor: this.lightColor,
        opacity: this.ledOpacity,
        transform: 'rotate(-2deg)',
        boxShadow: this.lightOn ? '0 0 ' + shadowBlur + 'px ' + this.lightColor + ', 0 0 ' + (shadowBlur * 1.5) + 'px ' + this.lightColor : 'none'
      };
    }
  },
  watch: {
    windmillOn: {
      handler(newVal) {
        if (newVal) {
          this.startAnimation();
        } else {
          this.stopAnimation();
        }
      },
      immediate: true
    },
    speed: {
      handler() {
        this.restartAnimation();
      }
    }
  },
  mounted() {
    this.startAnimation();
  },
  beforeUnmount() {
    this.stopAnimation();
  },
  methods: {
    startAnimation() {
      if (!this.animationTimer && this.windmillOn) {
        this.animate();
      }
    },
    stopAnimation() {
      if (this.animationTimer) {
        clearInterval(this.animationTimer);
        this.animationTimer = null;
      }
    },
    restartAnimation() {
      this.stopAnimation();
      this.startAnimation();
    },
    animate() {
      if (!this.windmillOn || this.speed === 0) {
        this.stopAnimation();
        return;
      }
      
      // 清除任何现有的定时器，避免多个定时器同时运行
      if (this.animationTimer) {
        clearInterval(this.animationTimer);
        this.animationTimer = null;
      }
      
      this.animationTimer = setInterval(() => {
        if (!this.windmillOn || this.speed === 0) {
          this.stopAnimation();
          return;
        }
        
        const increment = this.direction === 'cw' ? this.rotationSpeed / 60 : -this.rotationSpeed / 60;
        // 直接累加旋转值，不进行任何范围限制，让它自然增长
        this.rotation += increment;
      }, 16);
    },
    
    setDirection(dir) {
      this.direction = dir;
      // 重新启动动画以应用新方向
      if (this.speed > 0 && this.windmillOn) {
        this.restartAnimation();
      }
    }
  }
};
</script>