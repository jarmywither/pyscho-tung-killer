#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

// Frame-time based, input-only 360-degree turns. This header does not read or
// write game state. The caller adds delta_degrees to its current camera yaw.
namespace n_spin360
{
	enum class easing_t : int { none = 0, in = 1, out = 2, both = 3 };

	inline double clamp_speed( double value )
	{
		return std::isfinite( value ) ? std::clamp( value, 30.0, 1440.0 ) : 360.0;
	}
	inline int clamp_easing( int value ) { return value >= 0 && value <= 3 ? value : 0; }
	inline double clamp_easing_speed( double value )
	{
		return std::isfinite( value ) ? std::clamp( value, 0.1, 4.0 ) : 1.0;
	}

	struct settings_t {
		double degrees_per_second = 360.0;
		easing_t easing = easing_t::none;
		double easing_speed = 1.0;
	};

	inline settings_t sanitize_settings( settings_t settings )
	{
		settings.degrees_per_second = clamp_speed( settings.degrees_per_second );
		settings.easing = static_cast<easing_t>( clamp_easing( static_cast<int>( settings.easing ) ) );
		settings.easing_speed = clamp_easing_speed( settings.easing_speed );
		return settings;
	}

	inline double normalize_yaw( double yaw )
	{
		if ( !std::isfinite( yaw ) ) return 0.0;
		yaw = std::fmod( yaw, 360.0 );
		if ( yaw >= 180.0 ) yaw -= 360.0;
		if ( yaw < -180.0 ) yaw += 360.0;
		return yaw;
	}

	struct step_t {
		double delta_degrees = 0.0;
		bool active = false;
		std::uint64_t completed_turns = 0;
	};

	class controller_t
	{
	public:
		void reset()
		{
			*this = controller_t{};
		}

		bool active() const { return m_active; }
		double phase_degrees() const { return m_phase; }
		double angular_speed() const { return m_velocity; }
		// Arm an observed press even when its first clock sample has no elapsed
		// time. Repeated calls during a turn do not change its captured settings.
		void start( const settings_t& settings ) { if ( !m_active ) begin( settings, true ); }

		step_t update( double frame_seconds, bool held, const settings_t& settings )
		{
			step_t step;
			step.active = m_active;
			// Invalid clock samples do not consume or queue turns. The overflow
			// guard only excludes intervals whose possible yaw cannot fit double.
			if ( !std::isfinite( frame_seconds ) || frame_seconds < 0.0 ||
			     frame_seconds > ( std::numeric_limits<double>::max )() / 1440.0 ) return step;
			if ( !held ) {
				m_continuing = false;
				if ( m_active && !m_released ) finish_current_turn();
			}
			if ( frame_seconds == 0.0 ) return step;
			if ( !m_active ) {
				if ( !held ) return step;
				begin( settings, !m_continuing );
			}
			for ( ;; ) {
				const double left = m_duration - m_elapsed;
				if ( frame_seconds < left - time_tolerance() ) {
					const double adjusted = frame_seconds - m_elapsed_error;
					const double elapsed = m_elapsed + adjusted;
					m_elapsed_error = ( elapsed - m_elapsed ) - adjusted;
					m_elapsed = elapsed;
					const double old_phase = m_phase;
					sample_plan();
					step.delta_degrees += m_phase - old_phase;
					step.active = true;
					return step;
				}
				step.delta_degrees += 360.0 - m_phase;
				add_completed( step, 1.0 );
				m_elapsed = m_duration;
				m_phase = 360.0;
				m_velocity = m_released ? 0.0 : m_settings.degrees_per_second;
				m_active = step.active = false;
				m_continuing = !m_released && held;
				frame_seconds = ( std::max )( 0.0, frame_seconds - left );
				if ( !held || frame_seconds <= time_tolerance() ) return step;
				begin( settings, !m_continuing );
				if ( m_first ) continue;
				// Middle rotations have constant speed. Batch them arithmetically;
				// even a stalled frame cannot cause an unbounded per-turn loop.
				double whole = std::floor( frame_seconds / m_duration );
				frame_seconds = std::fmod( frame_seconds, m_duration );
				if ( m_duration - frame_seconds <= time_tolerance() ) { whole += 1.0; frame_seconds = 0.0; }
				step.delta_degrees += whole * 360.0;
				add_completed( step, whole );
				if ( frame_seconds <= time_tolerance() ) {
					m_phase = 360.0;
					m_active = step.active = false;
					m_continuing = true;
					return step;
				}
			}
		}

	private:
		struct segment_t { double time = 0.0, velocity = 0.0, acceleration = 0.0; };
		void add_segment( double time, double velocity, double acceleration )
		{
			if ( time <= 0.0 ) return;
			m_segments[m_count++] = { time, velocity, acceleration };
			m_duration += time;
		}
		void clear_plan()
		{
			m_count = 0;
			m_duration = m_elapsed = m_elapsed_error = 0.0;
			m_plan_phase = m_phase;
		}
		void begin( const settings_t& settings, bool first )
		{
			m_settings = sanitize_settings( settings );
			m_phase = 0.0;
			clear_plan();
			m_first = first;
			m_released = false;
			m_continuing = true;
			m_active = true;
			const double speed = m_settings.degrees_per_second;
			const bool in = first && ( m_settings.easing == easing_t::in || m_settings.easing == easing_t::both );
			const double ramp = in ? ramp_time() : 0.0;
			m_velocity = in ? 0.0 : speed;
			if ( in ) add_segment( ramp, 0.0, speed / ramp );
			add_segment( ( 360.0 - speed * ramp * 0.5 ) / speed, speed, 0.0 );
		}
		void finish_current_turn()
		{
			m_released = true;
			if ( m_settings.easing != easing_t::out && m_settings.easing != easing_t::both ) return;
			const double distance = ( std::max )( 0.0, 360.0 - m_phase );
			const double speed = m_settings.degrees_per_second, velocity = m_velocity;
			const double acceleration = speed / ramp_time();
			clear_plan();
			if ( distance <= 0.0 ) return;
			if ( velocity > 0.0 && distance <= velocity * velocity / ( 2.0 * acceleration ) ) {
				// Late release: compress the ramp into exactly the remaining arc.
				// Its initial velocity is unchanged, so there is no release snap.
				add_segment( 2.0 * distance / velocity, velocity, -velocity * velocity / ( 2.0 * distance ) );
				return;
			}
			// An immediate release during the first ease-in still needs to move.
			// Use a triangular/trapezoidal finish with continuous current velocity.
			const double peak = ( std::min )( speed, std::sqrt( acceleration * distance + velocity * velocity * 0.5 ) );
			const double accelerate_distance = ( peak * peak - velocity * velocity ) / ( 2.0 * acceleration );
			const double brake_distance = peak * peak / ( 2.0 * acceleration );
			add_segment( ( peak - velocity ) / acceleration, velocity, acceleration );
			add_segment( ( std::max )( 0.0, distance - accelerate_distance - brake_distance ) / peak, peak, 0.0 );
			add_segment( peak / acceleration, peak, -acceleration );
		}
		void sample_plan()
		{
			double left = m_elapsed, phase = m_plan_phase;
			for ( int i = 0; i < m_count; ++i ) {
				const auto& segment = m_segments[i];
				const double time = ( std::min )( left, segment.time );
				phase += segment.velocity * time + 0.5 * segment.acceleration * time * time;
				m_velocity = ( std::max )( 0.0, segment.velocity + segment.acceleration * time );
				left -= time;
				if ( left <= 0.0 ) break;
			}
			m_phase = std::clamp( phase, m_plan_phase, 360.0 );
		}
		double ramp_time() const { return 360.0 / m_settings.degrees_per_second * 0.5 / ( 1.0 + m_settings.easing_speed ); }
		double time_tolerance() const { return 32.0 * std::numeric_limits<double>::epsilon() * m_duration; }
		static void add_completed( step_t& step, double count )
		{
			const auto max_count = ( std::numeric_limits<std::uint64_t>::max )();
			step.completed_turns = count >= static_cast<double>( max_count - step.completed_turns ) ?
			    max_count : step.completed_turns + static_cast<std::uint64_t>( count );
		}
		settings_t m_settings{};
		segment_t m_segments[3]{};
		double m_duration = 0.0, m_elapsed = 0.0, m_elapsed_error = 0.0, m_phase = 0.0, m_plan_phase = 0.0, m_velocity = 0.0;
		int m_count = 0;
		bool m_active = false, m_continuing = false, m_released = false, m_first = true;
	};
}
