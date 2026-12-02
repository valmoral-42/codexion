/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:16:54 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:25:42 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

typedef enum e_scheduler
{
	FIFO,
	EDF,
}	t_scheduler;

typedef enum e_dongle_status
{
	STATUS_AVAILABLE,
	STATUS_USING,
}	t_dongle_status;

typedef struct s_params
{
	int			number_of_coders;
	long		time_to_burnout;
	long		time_to_compile;
	long		time_to_debug;
	long		time_to_refactor;
	int			number_of_compiles_required;
	long		dongle_cooldown;
	long		start_time;
	t_scheduler	scheduler;
}	t_params;

typedef struct s_request
{
	int		coder_id;
	long	priority;
	long	arrival;
}	t_request;

typedef struct s_heap
{
	t_request	*requests;
	int			size;
	int			max_size;
}	t_heap;

typedef struct s_dongle
{
	int				id;
	t_dongle_status	status;
	long			last_release_time;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	t_heap			heap;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	t_params		*params;
	t_dongle		*left_dongle;
	t_dongle		*right_dongle;
	int				compile_counter;
	long			last_compile_start;
	pthread_mutex_t	coder_mutex;
	pthread_mutex_t	*print_mutex;
	int				*stop_flag;
	pthread_mutex_t	*stop_mutex;
}	t_coder;

typedef struct s_data
{
	t_params		params;
	t_dongle		*dongles;
	t_coder			*coders;
	pthread_mutex_t	print_mutex;
	int				stop_flag;
	pthread_mutex_t	stop_mutex;
}	t_data;

long		get_time(void);
void		ft_usleep(t_coder *coder, long time_in_ms);
int			check_stop(t_coder *coder);
void		print_status(t_coder *coder, char *status);
void		clean_data(t_data *data);
int			parse_params(t_params *params, char **argv);
int			cmp_request(t_request a, t_request b, t_scheduler type);
void		heap_insert(t_heap *heap, t_request req, t_scheduler type);
t_request	heap_extract(t_heap *heap, t_scheduler type);
void		wait_first_request(t_coder *coder);
int			take_dongles(t_coder *coder);
void		return_dongles(t_coder *coder);
void		*coder_routine(void *arg);
int			run_simulation(t_data *data);
void		trigger_completion(t_data *data);
void		*monitor_routine(void *arg);

#endif
