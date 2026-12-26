<?php
/**
 * Plugin Name: Ghost Beat
 * Description: The Ghost Beat page with its screens, the installer for the M-VAVE FM-1 and a counter of installs. The counter keeps one number and nothing about visitors.
 * Version: 1.1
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

/* Activating makes the page once, next to OM-2 and with the same template. A page that is already there stays as it is. */
register_activation_hook( __FILE__, function () {
	add_option( 'ghostbeat_installs', 0, '', false );
	if ( get_page_by_path( 'ghost-beat' ) ) {
		return;
	}
	$like = get_page_by_path( 'om-2' );
	$html = str_replace( '{{FILES}}', plugins_url( 'files/', __FILE__ ), file_get_contents( __DIR__ . '/page.html' ) );
	$page = array(
		'post_type'      => 'page',
		'post_status'    => 'publish',
		'post_title'     => 'Ghost Beat',
		'post_name'      => 'ghost-beat',
		'post_content'   => "<!-- wp:html -->\n" . $html . "\n<!-- /wp:html -->",
		'comment_status' => 'closed',
		'ping_status'    => 'closed',
		'post_parent'    => $like ? $like->post_parent : 0,
		'menu_order'     => $like ? $like->menu_order : 0,
	);
	$id = wp_insert_post( wp_slash( $page ) );
	$template = $like ? get_post_meta( $like->ID, '_wp_page_template', true ) : '';
	if ( $id && ! is_wp_error( $id ) && $template ) {
		update_post_meta( $id, '_wp_page_template', $template );
	}
} );

/* What a link to the page shows: the theme's header writes the same picture and text for every page, so they are changed here for this one. */
add_action( 'template_redirect', function () {
	if ( ! is_page( 'ghost-beat' ) ) {
		return;
	}
	ob_start( function ( $h ) {
		$d = 'A step sequencer for the M-VAVE FM-1 synthesizer in which every step has its own chance. Install it from the browser.';
		$new = array(
			'og:image'       => plugins_url( 'files/ghost-beat-preview.png', __FILE__ ),
			'og:title'       => 'Ghost Beat',
			'og:description' => $d,
			'og:locale'      => 'en_US',
			'description'    => $d,
		);
		foreach ( $new as $k => $v ) {
			$r = preg_replace_callback( '/(<meta\s[^>]*(?:property|name)="' . preg_quote( $k, '/' ) . '"[^>]*content=")[^"]*/i', function ( $m ) use ( $v ) {
				return $m[1] . esc_attr( $v );
			}, $h );
			$h = null === $r ? $h : $r;
		}
		return $h;
	} );
} );

add_filter( 'plugin_action_links_' . plugin_basename( __FILE__ ), function ( $links ) {
	$page = get_page_by_path( 'ghost-beat' );
	if ( $page ) {
		$links[] = '<a href="' . esc_url( get_permalink( $page ) ) . '">View page</a>';
	}
	return $links;
} );
