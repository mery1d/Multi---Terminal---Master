import { ref } from 'vue';

/**
 * 设备权限组合式函数
 * 管理多端控制权限
 */
export const useDevicePermissions = () => {
  // 权限用户列表
  const permissionUsers = ref([
    { id: 1, name: '张三', device: '手机', status: '已连接', allowed: true },
    { id: 2, name: '李四', device: '平板', status: '未连接', allowed: false }
  ]);
  
  // 显示添加用户弹窗
  const showAddUserModal = ref(false);
  
  // 处理权限变更
  const handlePermissionChange = async (userId, value) => {
    const user = permissionUsers.value.find(u => u.id === userId);
    if (user) {
      user.allowed = value;
      
      try {
        // 调用后端API: PUT /api/device/:id/permissions/:userId
        // TODO: 替换为实际的API调用
        
        // 实际项目中应该是这样调用API:
        // const response = await request.put(`/api/device/${deviceId}/permissions/${userId}`, {
        //   allowed: value
        // });
        
        // 模拟API调用成功提示
        console.log('用户权限已更新:', userId, value);
        
      } catch (error) {
        console.error('更新用户权限失败:', error);
        // 失败时回滚设置
        user.allowed = !value;
      }
    }
  };
  
  // 添加用户
  const addUser = async (userData) => {
    try {
      // 调用后端API: POST /api/device/:id/permissions
      // TODO: 替换为实际的API调用
      
      // 实际项目中应该是这样调用API:
      // const response = await request.post(`/api/device/${deviceId}/permissions`, userData);
      // const newUser = response.data;
      // permissionUsers.value.push(newUser);
      
      // 模拟添加用户
      const newUser = {
        id: permissionUsers.value.length + 1,
        name: userData.name,
        device: '新设备',
        status: '待连接',
        allowed: true
      };
      
      permissionUsers.value.push(newUser);
      showAddUserModal.value = false;
      
      uni.showToast({
        title: '添加成功',
        icon: 'success'
      });
      
    } catch (error) {
      console.error('添加用户失败:', error);
      uni.showToast({
        title: '添加失败',
        icon: 'none'
      });
    }
  };
  
  // 加载设备权限列表
  const loadDevicePermissions = async () => {
    try {
      // 调用后端API: GET /api/device/:id/permissions
      // TODO: 替换为实际的API调用
      
      // 实际项目中应该是这样调用API:
      // const response = await request.get(`/api/device/${deviceId}/permissions`);
      // permissionUsers.value = response.data;
      
    } catch (error) {
      console.error('加载设备权限列表失败:', error);
    }
  };
  
  // 显示添加用户弹窗
  const toggleAddUserModal = () => {
    showAddUserModal.value = !showAddUserModal.value;
  };
  
  return {
    permissionUsers,
    showAddUserModal,
    handlePermissionChange,
    addUser,
    loadDevicePermissions,
    toggleAddUserModal
  };
};