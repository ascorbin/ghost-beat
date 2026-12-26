<?php
/**
 * Plugin Name: Ghost Beat Counter
 * Description: Counts how often Ghost Beat was installed from its page. Keeps one number and nothing about visitors.
 * Version: 1.0
 * Author: Owi Mahn
 * License: MIT
 */
if ( ! defined( 'ABSPATH' ) ) {
	exit;
}
add_action( 'rest_api_init', function () {
	$read = function () {
		return rest_ensure_response( array( 'n' => (int) get_option( 'ghostbeat_installs', 0 ) ) );
	};
	register_rest_route( 'ghostbeat/v1', '/installs', array(
		array( 'methods' => 'GET', 'permission_callback' => '__return_true', 'callback' => $read ),
		array( 'methods' => 'POST', 'permission_callback' => '__return_true', 'callback' => function () use ( $read ) {
			global $wpdb;
			add_option( 'ghostbeat_installs', 0, '', false );
			$wpdb->query( $wpdb->prepare( "UPDATE {$wpdb->options} SET option_value = option_value + 1 WHERE option_name = %s", 'ghostbeat_installs' ) );
			wp_cache_delete( 'ghostbeat_installs', 'options' );
			return $read();
		} ),
	) );
} );
