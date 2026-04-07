<script>
	import websocketService from './services/websocket-service.js';
	
export default {
		onLaunch: function() {
			console.log('App Launch')
		},
		onShow: function() {
			console.log('App Show')
		},
		onHide: function() {
			console.log('App Hide')
		},
		onUnload: function() {
			console.log('App Unload, disconnecting WebSocket');
			websocketService.disconnect();
		}
	}
</script>

<style>
	/*每个页面公共css */
</style>
