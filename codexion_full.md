==> Makefile <==
NAME = codexion

CC = cc
CFLAGS = -Wall -Wextra -Werror -pthread

SRCS = source/main.c source/parser.c source/simulation.c source/dongle_manager.c source/scheduler.c source/monitor.c source/utils.c

OBJS = $(SRCS:.c=.o)
HEADERS = source/codexion.h

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re

==> source/codexion.h <==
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

==> source/dongle_manager.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_manager.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:30 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:25:59 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static t_request	get_request(t_coder *coder)
{
	t_request	req;

	req.coder_id = coder->id;
	req.arrival = get_time();
	if (coder->params->scheduler == FIFO)
		req.priority = req.arrival;
	else
	{
		pthread_mutex_lock(&coder->coder_mutex);
		req.priority = coder->last_compile_start
			+ coder->params->time_to_burnout;
		pthread_mutex_unlock(&coder->coder_mutex);
	}
	return (req);
}

static void	sync_pair(t_coder *coder, t_dongle **a, t_dongle **b, int lock)
{
	if (coder->left_dongle->id < coder->right_dongle->id)
	{
		*a = coder->left_dongle;
		*b = coder->right_dongle;
	}
	else
	{
		*a = coder->right_dongle;
		*b = coder->left_dongle;
	}
	if (lock)
	{
		pthread_mutex_lock(&(*a)->mutex);
		pthread_mutex_lock(&(*b)->mutex);
	}
	else
	{
		pthread_mutex_unlock(&(*b)->mutex);
		pthread_mutex_unlock(&(*a)->mutex);
	}
}

static int	can_claim(t_coder *coder, t_dongle *dongle)
{
	return (dongle->status == STATUS_AVAILABLE
		&& dongle->heap.requests[0].coder_id == coder->id
		&& get_time() >= dongle->last_release_time
		+ coder->params->dongle_cooldown);
}

int	take_dongles(t_coder *coder)
{
	t_dongle	*first;
	t_dongle	*second;

	sync_pair(coder, &first, &second, 1);
	heap_insert(&first->heap, get_request(coder), coder->params->scheduler);
	heap_insert(&second->heap, get_request(coder), coder->params->scheduler);
	while (check_stop(coder) == 0)
	{
		if (can_claim(coder, first) && can_claim(coder, second))
		{
			heap_extract(&first->heap, coder->params->scheduler);
			heap_extract(&second->heap, coder->params->scheduler);
			first->status = STATUS_USING;
			second->status = STATUS_USING;
			sync_pair(coder, &first, &second, 0);
			print_status(coder, "has taken a dongle");
			return (print_status(coder, "has taken a dongle"), 0);
		}
		sync_pair(coder, &first, &second, 0);
		usleep(200);
		sync_pair(coder, &first, &second, 1);
	}
	return (sync_pair(coder, &first, &second, 0), 1);
}

void	return_dongles(t_coder *coder)
{
	pthread_mutex_lock(&coder->left_dongle->mutex);
	coder->left_dongle->status = STATUS_AVAILABLE;
	coder->left_dongle->last_release_time = get_time();
	pthread_cond_broadcast(&coder->left_dongle->cond);
	pthread_mutex_unlock(&coder->left_dongle->mutex);
	pthread_mutex_lock(&coder->right_dongle->mutex);
	coder->right_dongle->status = STATUS_AVAILABLE;
	coder->right_dongle->last_release_time = get_time();
	pthread_cond_broadcast(&coder->right_dongle->cond);
	pthread_mutex_unlock(&coder->right_dongle->mutex);
}

==> source/main.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:41 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:26:18 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	cleanup_partial(t_data *data, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_mutex_destroy(&data->coders[i].coder_mutex);
		pthread_mutex_destroy(&data->dongles[i].mutex);
		pthread_cond_destroy(&data->dongles[i].cond);
		free(data->dongles[i].heap.requests);
		i++;
	}
	pthread_mutex_destroy(&data->print_mutex);
	pthread_mutex_destroy(&data->stop_mutex);
	free(data->dongles);
	free(data->coders);
}

static int	init_node_sync(t_dongle *dongle, t_coder *coder)
{
	if (pthread_mutex_init(&dongle->mutex, NULL) != 0)
		return (1);
	if (pthread_cond_init(&dongle->cond, NULL) != 0)
		return (pthread_mutex_destroy(&dongle->mutex), 1);
	if (pthread_mutex_init(&coder->coder_mutex, NULL) != 0)
		return (pthread_cond_destroy(&dongle->cond),
			pthread_mutex_destroy(&dongle->mutex), 1);
	return (0);
}

static int	init_node(t_data *data, int i)
{
	data->dongles[i].id = i + 1;
	data->dongles[i].status = STATUS_AVAILABLE;
	data->dongles[i].last_release_time = 0;
	data->dongles[i].heap.max_size = data->params.number_of_coders;
	data->dongles[i].heap.size = 0;
	data->dongles[i].heap.requests = malloc(
			data->params.number_of_coders * sizeof(t_request));
	if (!data->dongles[i].heap.requests)
		return (1);
	if (init_node_sync(&data->dongles[i], &data->coders[i]) != 0)
		return (free(data->dongles[i].heap.requests), 1);
	data->coders[i].id = i + 1;
	data->coders[i].params = &data->params;
	data->coders[i].left_dongle = &data->dongles[i];
	data->coders[i].right_dongle = &data->dongles[
		(i + 1) % data->params.number_of_coders];
	data->coders[i].compile_counter = 0;
	data->coders[i].print_mutex = &data->print_mutex;
	data->coders[i].stop_flag = &data->stop_flag;
	data->coders[i].stop_mutex = &data->stop_mutex;
	return (0);
}

static int	init_data(t_data *data)
{
	int	i;

	if (pthread_mutex_init(&data->print_mutex, NULL) != 0)
		return (1);
	if (pthread_mutex_init(&data->stop_mutex, NULL) != 0)
		return (pthread_mutex_destroy(&data->print_mutex), 1);
	data->stop_flag = 0;
	data->dongles = malloc(data->params.number_of_coders * sizeof(t_dongle));
	data->coders = malloc(data->params.number_of_coders * sizeof(t_coder));
	if (!data->dongles || !data->coders)
		return (cleanup_partial(data, 0), 1);
	i = -1;
	while (++i < data->params.number_of_coders)
		if (init_node(data, i) != 0)
			return (cleanup_partial(data, i), 1);
	return (0);
}

int	main(int argc, char **argv)
{
	t_data	data;
	int		status;

	if (argc != 9)
	{
		printf("Error: 9 arguments needed!\n");
		if (argv[1] && (!(strcmp(argv[1], "usage")) || !(strcmp(argv[1], "-h"))
				|| !(strcmp(argv[1], "help")) || !(strcmp(argv[1], "wtf"))))
			printf("Usage: ./codexion [number_of_coders] [time_to_burnout] "
				"[time_to_compile] [time_to_debug] [time_to_refactor] "
				"[number_of_compiles] [dongle_cooldown] [scheduler]\n");
		return (1);
	}
	if (parse_params(&data.params, argv) == 1)
		return (1);
	if (init_data(&data) == 1)
		return (1);
	status = run_simulation(&data);
	clean_data(&data);
	return (status);
}

==> source/monitor.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:49 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:26:33 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	wake_up_all(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->params.number_of_coders)
	{
		pthread_mutex_lock(&data->dongles[i].mutex);
		pthread_cond_broadcast(&data->dongles[i].cond);
		pthread_mutex_unlock(&data->dongles[i].mutex);
		i++;
	}
}

static void	trigger_burnout(t_data *data, int i)
{
	pthread_mutex_lock(&data->print_mutex);
	pthread_mutex_lock(&data->stop_mutex);
	if (data->stop_flag == 0)
	{
		data->stop_flag = 1;
		printf("%ld %d burned out\n",
			get_time() - data->params.start_time, data->coders[i].id);
	}
	pthread_mutex_unlock(&data->stop_mutex);
	pthread_mutex_unlock(&data->print_mutex);
	wake_up_all(data);
}

void	trigger_completion(t_data *data)
{
	pthread_mutex_lock(&data->stop_mutex);
	data->stop_flag = 1;
	pthread_mutex_unlock(&data->stop_mutex);
	wake_up_all(data);
}

static int	check_coder_status(t_data *data, int i, int *finished)
{
	pthread_mutex_lock(&data->coders[i].coder_mutex);
	if (data->coders[i].compile_counter
		>= data->params.number_of_compiles_required)
		(*finished)++;
	else if (get_time() - data->coders[i].last_compile_start
		>= data->params.time_to_burnout)
	{
		pthread_mutex_unlock(&data->coders[i].coder_mutex);
		trigger_burnout(data, i);
		return (1);
	}
	pthread_mutex_unlock(&data->coders[i].coder_mutex);
	return (0);
}

void	*monitor_routine(void *arg)
{
	t_data	*data;
	int		finished;
	int		i;

	data = (t_data *)arg;
	while (check_stop(&data->coders[0]) == 0)
	{
		finished = 0;
		i = -1;
		while (++i < data->params.number_of_coders)
			if (check_coder_status(data, i, &finished))
				return (NULL);
		if (finished == data->params.number_of_coders)
		{
			trigger_completion(data);
			return (NULL);
		}
		usleep(1000);
	}
	return (NULL);
}

==> source/parser.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 18:48:23 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:26:45 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	ft_atoi(const char *str)
{
	int		num;
	int		digit;
	size_t	i;

	num = 0;
	i = 0;
	while ((str[i] >= 9 && str[i] <= 13) || str[i] == ' ')
		i++;
	if (str[i] == '-')
		return (-1);
	if (str[i] == '+')
		i++;
	if (str[i] < '0' || str[i] > '9')
		return (-1);
	while (str[i] >= '0' && str[i] <= '9')
	{
		digit = str[i] - '0';
		if (num > (2147483647 - digit) / 10)
			return (-1);
		num = num * 10 + digit;
		i++;
	}
	if (str[i])
		return (-1);
	return (num);
}

static int	validate_params(t_params *params)
{
	if (params->number_of_coders <= 0)
		printf("Error: invalid number_of_coders\n");
	if (params->time_to_burnout <= 0)
		printf("Error: invalid time_to_burnout\n");
	if (params->time_to_compile <= 0)
		printf("Error: invalid time_to_compile\n");
	if (params->time_to_debug <= 0)
		printf("Error: invalid time_to_debug\n");
	if (params->time_to_refactor <= 0)
		printf("Error: invalid time_to_refactor\n");
	if (params->number_of_compiles_required <= 0)
		printf("Error: invalid number_of_compiles_required\n");
	if (params->dongle_cooldown < 0)
		printf("Error: invalid dongle_cooldown\n");
	if ((params->number_of_coders <= 0) || (params->time_to_burnout <= 0)
		|| (params->time_to_compile <= 0) || (params->time_to_debug <= 0)
		|| (params->time_to_refactor <= 0)
		|| (params->number_of_compiles_required <= 0)
		|| (params->dongle_cooldown < 0))
		return (1);
	return (0);
}

int	parse_params(t_params *params, char **argv)
{
	int	status;

	params->number_of_coders = ft_atoi(argv[1]);
	params->time_to_burnout = ft_atoi(argv[2]);
	params->time_to_compile = ft_atoi(argv[3]);
	params->time_to_debug = ft_atoi(argv[4]);
	params->time_to_refactor = ft_atoi(argv[5]);
	params->number_of_compiles_required = ft_atoi(argv[6]);
	params->dongle_cooldown = ft_atoi(argv[7]);
	status = validate_params(params);
	if (strcmp(argv[8], "edf") == 0)
		params->scheduler = EDF;
	else if (strcmp(argv[8], "fifo") == 0)
		params->scheduler = FIFO;
	else
		return (printf("Error: scheduler must be edf or fifo\n"), 1);
	return (status);
}

==> source/scheduler.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:56 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:27:02 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	cmp_request(t_request a, t_request b, t_scheduler type)
{
	if (type == FIFO)
		return (a.priority < b.priority);
	if (a.priority != b.priority)
		return (a.priority < b.priority);
	if (a.arrival != b.arrival)
		return (a.arrival < b.arrival);
	return (a.coder_id < b.coder_id);
}

void	heap_insert(t_heap *heap, t_request req, t_scheduler type)
{
	int			child;
	int			parent;
	t_request	tmp;

	child = heap->size;
	heap->size++;
	heap->requests[child] = req;
	while (child > 0)
	{
		parent = (child - 1) / 2;
		if (cmp_request(heap->requests[child], heap->requests[parent], type))
		{
			tmp = heap->requests[child];
			heap->requests[child] = heap->requests[parent];
			heap->requests[parent] = tmp;
			child = parent;
		}
		else
			break ;
	}
}

t_request	heap_extract(t_heap *heap, t_scheduler type)
{
	t_request	extracted;
	t_request	tmp;
	int			parent;
	int			smallest;

	extracted = heap->requests[0];
	heap->requests[0] = heap->requests[--heap->size];
	parent = 0;
	while (2 * parent + 1 < heap->size)
	{
		smallest = 2 * parent + 1;
		if (smallest + 1 < heap->size && cmp_request(
				heap->requests[smallest + 1], heap->requests[smallest], type))
			smallest++;
		if (cmp_request(heap->requests[smallest], heap->requests[parent], type))
		{
			tmp = heap->requests[parent];
			heap->requests[parent] = heap->requests[smallest];
			heap->requests[smallest] = tmp;
			parent = smallest;
		}
		else
			break ;
	}
	return (extracted);
}

void	wait_first_request(t_coder *coder)
{
	int		count;
	long	busy_time;
	long	delay;
	long	rank;

	if (coder->params->scheduler == FIFO)
	{
		if (coder->id % 2 != 0)
			usleep(1000);
		return ;
	}
	count = coder->params->number_of_coders;
	busy_time = coder->params->time_to_compile + coder->params->dongle_cooldown;
	delay = (coder->id % 2) * busy_time;
	if (count % 2 != 0)
	{
		rank = (coder->id - 1) / 2;
		if (coder->id % 2 == 0)
			rank += count / 2 + 1;
		delay = (rank * busy_time + count / 2 - 1) / (count / 2);
	}
	if (coder->params->number_of_compiles_required > 1)
		delay++;
	ft_usleep(coder, coder->params->start_time + delay - get_time());
}

==> source/simulation.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:01 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:27:15 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	do_compiling(t_coder *coder)
{
	print_status(coder, "is compiling");
	pthread_mutex_lock(&coder->coder_mutex);
	coder->last_compile_start = get_time();
	pthread_mutex_unlock(&coder->coder_mutex);
	ft_usleep(coder, coder->params->time_to_compile);
	if (check_stop(coder) == 0)
	{
		pthread_mutex_lock(&coder->coder_mutex);
		coder->compile_counter++;
		pthread_mutex_unlock(&coder->coder_mutex);
	}
}

static void	do_post_compile(t_coder *coder)
{
	print_status(coder, "is debugging");
	ft_usleep(coder, coder->params->time_to_debug);
	print_status(coder, "is refactoring");
	ft_usleep(coder, coder->params->time_to_refactor);
}

static int	should_continue_compiling(t_coder *coder)
{
	int	count;

	pthread_mutex_lock(&coder->coder_mutex);
	count = coder->compile_counter;
	pthread_mutex_unlock(&coder->coder_mutex);
	if (count >= coder->params->number_of_compiles_required)
		return (0);
	return (1);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;

	coder = (t_coder *)arg;
	if (coder->params->number_of_coders == 1)
	{
		print_status(coder, "has taken a dongle");
		while (check_stop(coder) == 0)
			usleep(1000);
		return (NULL);
	}
	wait_first_request(coder);
	while (check_stop(coder) == 0 && should_continue_compiling(coder))
	{
		if (take_dongles(coder) == 1)
			break ;
		do_compiling(coder);
		return_dongles(coder);
		if (check_stop(coder) == 1)
			break ;
		do_post_compile(coder);
	}
	return (NULL);
}

int	run_simulation(t_data *data)
{
	pthread_t	monitor_thread;
	pthread_t	*coder_threads;
	int			i;
	int			failed;

	coder_threads = malloc(data->params.number_of_coders * sizeof(pthread_t));
	if (!coder_threads)
		return (1);
	data->params.start_time = get_time();
	i = -1;
	while (++i < data->params.number_of_coders)
		data->coders[i].last_compile_start = data->params.start_time;
	if (pthread_create(&monitor_thread, NULL, monitor_routine, data) != 0)
		return (free(coder_threads), 1);
	i = -1;
	while (++i < data->params.number_of_coders)
		if (pthread_create(&coder_threads[i], NULL, coder_routine,
				&data->coders[i]) != 0 && (trigger_completion(data), 1))
			break ;
	failed = (i != data->params.number_of_coders);
	pthread_join(monitor_thread, NULL);
	while (--i >= 0)
		pthread_join(coder_threads[i], NULL);
	free(coder_threads);
	return (failed);
}

==> source/utils.c <==
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:26:05 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:27:27 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

void	ft_usleep(t_coder *coder, long time_in_ms)
{
	long	target_time;

	target_time = get_time() + time_in_ms;
	while (get_time() < target_time && check_stop(coder) == 0)
		usleep(100);
}

int	check_stop(t_coder *coder)
{
	int	status;

	pthread_mutex_lock(coder->stop_mutex);
	status = *(coder->stop_flag);
	pthread_mutex_unlock(coder->stop_mutex);
	return (status);
}

void	print_status(t_coder *coder, char *status)
{
	long	time;

	pthread_mutex_lock(coder->print_mutex);
	if (check_stop(coder) == 0)
	{
		time = get_time() - coder->params->start_time;
		printf("%ld %d %s\n", time, coder->id, status);
	}
	pthread_mutex_unlock(coder->print_mutex);
}

void	clean_data(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->params.number_of_coders)
	{
		pthread_mutex_destroy(&data->coders[i].coder_mutex);
		pthread_mutex_destroy(&data->dongles[i].mutex);
		pthread_cond_destroy(&data->dongles[i].cond);
		free(data->dongles[i].heap.requests);
		i++;
	}
	pthread_mutex_destroy(&data->print_mutex);
	pthread_mutex_destroy(&data->stop_mutex);
	free(data->dongles);
	free(data->coders);
}
