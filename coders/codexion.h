/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/05 16:22:06 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/05 16:22:08 by valmoral         ###   ########.fr       */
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

typedef enum e_coder_status
{
	STATUS_COMPILING,
	STATUS_DEBUGGING,
	STATUS_REFACTORING,
	STATUS_WAITING,
	STATUS_BURNED,
}	t_coder_status;

typedef enum e_dongle_status
{
	STATUS_AVAILABLE,
	STATUS_USING,
	STATUS_COOLDOWN,
}	t_dongle_status;

typedef enum e_scheduler
{
	FIFO,
	EDF,
}	t_scheduler;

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
	t_coder_status	status;
	t_params		*params;
	t_dongle		*left_dongle;
	t_dongle		*right_dongle;
	int				compile_counter;
	long			last_compile_start;
	pthread_mutex_t	mutex;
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

int			validate_args(char **argv);
int			parse_params(t_params *params, char **argv);
int			check_params(t_params *params);
int			init_dongles(t_data *data);
int			init_coders(t_data *data);
int			check_compiles(t_coder *coder);
long		get_time(void);
void		do_compiling(t_coder *coder);
void		do_debugging(t_coder *coder);
void		do_refactoring(t_coder *coder);
void		*coder_routine(void *arg);
int			check_stop(t_coder *coder);
void		*monitor_routine(void *arg);
void		print_status(t_coder *coder, char *status);
void		heap_insert(t_heap *heap, t_request request);
void		ft_usleep(long time_in_ms);
long		get_last_compile(t_coder *coder);
t_request	heap_extract(t_heap *heap);

#endif